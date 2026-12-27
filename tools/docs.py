"""Build the allowlisted public reference with Doxygen and check local links."""

import re
import shutil
import subprocess
import sys
import tempfile
from html.parser import HTMLParser
from pathlib import Path
from urllib.parse import unquote, urlsplit

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "build/docs/html"
REPO = "https://github.com/OurPaintTeam/OurPaint-Desktop-UI"
PAGES = ("README.md", "docs/Integration.md", "Architecture.md", "docs/Styles.md",
         "docs/Rendering.md", "docs/Logger.md", "docs/Build.md", "CHANGELOG.md")
HEADERS = ("Lib/Application/UIManager.h", "Lib/Application/UIControlTypes.h",
           "Lib/Actions/ActionTypes.h", "Lib/Documents/DocumentInfo.h",
           "Lib/Documents/DocumentFileInfo.h", "Lib/Settings/SettingsData.h")
LINK = re.compile(r'\[([^\]\n]+)\]\(([^)\n]+)\)')


def page_id(path):
    return "index" if path == "README.md" else "guide_" + Path(path).stem.lower()


def source_path(path, href):
    dest = (ROOT / path).parent / unquote(href)
    if not dest.resolve().is_relative_to(ROOT) or not dest.exists():
        raise ValueError(f"{path}: broken source link {href}")
    return dest.resolve().relative_to(ROOT).as_posix()


def markdown(path, revision):
    text = (ROOT / path).read_text(encoding="utf-8")
    heading, body = text.split("\n", 1)
    if not heading.startswith("# "):
        raise ValueError(f"{path}: expected a level-one heading")
    name = page_id(path)
    directive = "@mainpage" if name == "index" else f"@page {name}"

    def rewrite(match):
        label, href = match.groups()
        url = urlsplit(href)
        if url.scheme in ("https", "http", "mailto"):
            return match.group()
        target = source_path(path, url.path) if url.path else path
        if target.endswith(".md") and target not in PAGES:
            raise ValueError(f"{path}: private Markdown link {target}")
        if target in PAGES:
            link = page_id(target) + ".html"
        else:
            kind = "tree" if (ROOT / target).is_dir() else "blob"
            link = f"{REPO}/{kind}/{revision}/{target}"
        if url.fragment:
            link += "#" + url.fragment
        return f"[{label}]({link})"

    parts = body.split("```")
    for index in range(0, len(parts), 2):
        parts[index] = LINK.sub(rewrite, parts[index])
    return f"{directive} {heading[2:]}\n" + "```".join(parts)


class Links(HTMLParser):
    def __init__(self):
        super().__init__()
        self.anchors = set()
        self.urls = []

    def handle_starttag(self, tag, attrs):
        for key, value in attrs:
            if key in ("id", "name"):
                self.anchors.add(value)
            if value and key in ("href", "src"):
                self.urls.append(value)


def check_site(root):
    pages = {}
    for page in root.rglob("*.html"):
        data = Links()
        data.feed(page.read_text(encoding="utf-8"))
        pages[page.resolve()] = data
    for name in PAGES:
        if (root / (page_id(name) + ".html")).resolve() not in pages:
            raise ValueError("Missing HTML guide for " + name)
    if not any("setMainEditorWindowRender" in f.read_text(encoding="utf-8")
               for f in root.glob("class*Manager.html")):
        raise ValueError("UIManager API missing")
    errors = []
    for path, data in pages.items():
        for href in data.urls:
            url = urlsplit(href)
            if url.scheme or url.netloc:
                continue
            target = (path.parent / unquote(url.path)).resolve() if url.path else path
            if not target.is_relative_to(root.resolve()) or not target.is_file():
                errors.append(f"{path.name}: broken link {href}")
            elif url.fragment and target in pages and unquote(url.fragment) not in pages[target].anchors:
                errors.append(f"{path.name}: missing anchor {href}")
    if errors:
        raise ValueError("\n".join(sorted(set(errors))))
    print(f"Checked {len(pages)} HTML pages, {sum(len(p.urls) for p in pages.values())} links and assets")


def main():
    git = subprocess.run(["git", "rev-parse", "--verify", "HEAD"], cwd=ROOT, text=True, capture_output=True)
    revision = git.stdout.strip() if git.returncode == 0 else "dev"
    # Stage only public inputs. Old files must never survive into a new artifact.
    if not OUT.resolve().is_relative_to(ROOT) or OUT.is_symlink():
        raise ValueError(f"Unsafe documentation output {OUT}")
    OUT.parent.mkdir(exist_ok=True, parents=True)
    if OUT.exists():
        shutil.rmtree(OUT)
    with tempfile.TemporaryDirectory(dir=OUT.parent) as tmp:
        stage = Path(tmp)
        for file in PAGES:
            (stage / Path(file).name).write_text(markdown(file, revision), encoding="utf-8")
        config = (ROOT / "docs/Doxyfile").read_text(encoding="utf-8")
        config += "\nPROJECT_NUMBER = " + revision[:10]
        config += "\nINPUT = " + stage.relative_to(ROOT).as_posix() + " " + " ".join(HEADERS) + "\n"
        subprocess.run(["doxygen", "-"], cwd=ROOT, input=config, text=True, check=True)
    check_site(OUT)


if __name__ == "__main__":
    try:
        main()
    except (ValueError, OSError, subprocess.CalledProcessError) as error:
        sys.exit(str(error))
