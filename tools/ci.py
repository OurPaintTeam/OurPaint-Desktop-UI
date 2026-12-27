"""Classify repository changes and reject missing, skipped or failed required checks."""

import json
import os
import re
import subprocess
import sys
from pathlib import Path

MATRIX = {"build", "linux-sanitizers", "wasm", "static-qt", "macos", "rhi-navigation"}
COMMON = {"scope", "documentation", "format-check"}


def needs_build(event, paths):
    def guide(path):
        return path.endswith(".md") or path in {"docs/Doxyfile", "docs/site.css"}
    return event != "pull_request" or not paths or not all(map(guide, paths))


def classify():
    event = os.environ["GITHUB_EVENT_NAME"]
    payload = json.loads(Path(os.environ["GITHUB_EVENT_PATH"]).read_text(encoding="utf-8"))
    if event == "pull_request":
        pr = payload["pull_request"]
        if not re.search(r"\b(?:refs?|fix(?:es)?|close[sd]?|resolve[sd]?)\s+#\d+\b", pr["body"] or "", re.I):
            raise ValueError("Link an issue in the pull request body, for example Refs #42")
        base = pr["base"]["sha"]
    elif event == "merge_group":
        base = payload["merge_group"]["base_sha"]
    else:
        base = payload["before"]
        if not base.strip("0"):
            base = subprocess.check_output(["git", "hash-object", "-w", "-t", "tree", "--stdin"], input=b"").decode().strip()
    if not re.fullmatch("[a-f0-9]{40}", base):
        raise ValueError("Unexpected base object")
    diff = subprocess.check_output(["git", "diff", "-z", "--no-renames", "--name-only", base, "HEAD"])
    paths = [os.fsdecode(p) for p in diff.split(b"\0") if p]
    full = needs_build(event, paths)
    print(f"{len(paths)} changed paths. Build matrix required = {full}")
    with open(os.environ["GITHUB_OUTPUT"], "a", encoding="utf-8") as output:
        print("full=" + str(full).lower(), file=output)
        print("base=" + base, file=output)


def verify(results, full):
    if full not in {"true", "false"}:
        raise ValueError("No scope result")
    required = {key: "success" for key in COMMON}
    required.update({key: "success" if full == "true" else "skipped" for key in MATRIX})
    failures = []
    for key in sorted(required.keys() | results.keys()):
        actual = results.get(key, {}).get("result", "missing")
        if actual != required.get(key):
            failures.append(f"{key} was {actual}, expected {required.get(key, 'a classified job')}")
    if failures:
        raise ValueError("\n".join(failures))


if __name__ == "__main__":
    try:
        if sys.argv[1] == "scope":
            classify()
        elif sys.argv[1] == "verify":
            verify(json.loads(os.environ["CHECKS"]), os.environ["FULL"])
        else:
            sys.exit("Expected scope or verify")
    except (ValueError, KeyError) as error:
        sys.exit(str(error))
