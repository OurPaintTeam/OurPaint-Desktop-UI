"""Verify the active CI toolchain really rejects every blocking category."""

import argparse
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BLOCKING = {
    "clang-analyzer-core.NullDereference": "int test() { int *p = nullptr; return *p; }",
    "clang-analyzer-core.DivideZero": "int test() { int zero = 0; return 1 / zero; }",
    "bugprone-dangling-handle":
        "#include <string>\n#include <string_view>\nstd::string value();\n"
        "void test() { std::string_view view = value(); (void)view; }",
    "bugprone-use-after-move":
        "#include <string>\n#include <utility>\nvoid take(std::string);\n"
        "int test(std::string text) { take(std::move(text)); return text.size(); }",
    "cppcoreguidelines-virtual-class-destructor": "struct Interface { virtual void run() = 0; };",
    "readability-braces-around-statements": "void test(bool flag) { if (flag) return; }",
    "readability-else-after-return": "int test(bool flag) { if (flag) { return 1; } else { return 0; } }",
}
ADVISORY = {
    "readability-identifier-naming", "readability-magic-numbers", "readability-function-cognitive-complexity",
    "modernize-use-override", "modernize-use-nullptr", "performance-unnecessary-copy-initialization",
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", nargs="?", default="clang-tidy-18")
    tidy = parser.parse_args().binary
    base = [tidy, "--config-file=" + str(ROOT / ".clang-tidy")]
    subprocess.run(base + ["--verify-config"], check=True)
    listing = subprocess.check_output(base + ["--list-checks"], text=True)
    enabled = {line.strip() for line in listing.splitlines() if line.startswith(" ")}
    expected = set(BLOCKING) | ADVISORY
    # The analyzer also reports internal dependency checks on some LLVM releases.
    if expected - enabled:
        raise SystemExit(f"Missing checks: {expected - enabled}")
    policy = (ROOT / ".clang-tidy").read_text(encoding="utf-8").splitlines()
    for field, names in (("Checks", expected | {"-*"}), ("WarningsAsErrors", set(BLOCKING))):
        line = next(line for line in policy if line.startswith(field + ":"))
        if set(line.split(":", 1)[1].strip().strip("'").split(",")) != names:
            raise SystemExit(f"Wrong set of rules in {field}")
    with tempfile.TemporaryDirectory() as folder:
        source = Path(folder, "example.cc")
        for rule, snippet in BLOCKING.items():
            source.write_text(snippet + "\n", encoding="utf-8")
            check = subprocess.run(base + [str(source), "--", "-std=c++20"],
                                   stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
            if check.returncode != 1 or not any("error:" in line and rule in line for line in check.stdout.splitlines()):
                raise SystemExit(f"Expected a blocking {rule} diagnostic\n{check.stdout}")
            print(f"Verified {rule}")


if __name__ == "__main__":
    main()
