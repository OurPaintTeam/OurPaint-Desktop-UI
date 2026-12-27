# Agent guide

Work from the checkout root. Follow [CONTRIBUTING.md](CONTRIBUTING.md) for branch and PR routing, [CODE_STYLE.md](CODE_STYLE.md) for syntax, [Lib/AGENTS.md](Lib/AGENTS.md) for dependency boundaries and [REVIEW.md](REVIEW.md) for review cases. [Architecture.md](Architecture.md) describes the host contract. The base branch's [.github/CODEOWNERS](.github/CODEOWNERS) identifies reviewers.

## Before editing

1. Read the issue or task and inspect `git status --short --branch`. Compare the working branch with its actual target. Preserve unrelated work and partially staged changes.
2. Identify the owning module, caller and observable result. For a regression, reproduce the failing case first or explain what requires a platform or host.
3. Work in this library. A host-specific issue needs a reproduction and the exact missing evidence. Do not edit sibling projects, change organization policy or grant yourself review permissions.

## While editing

- Use one branch per issue. Keep formatting-only changes separate. Never force-push a shared branch or push directly to dev or main.
- Prefer the minimum interface extension. Preserve existing enum values, signal payloads, ownership and Web guards. Update the public guide and [CHANGELOG.md](CHANGELOG.md) for consumer-facing changes.
- Edit the sources of generated data. Keep generated headers, translations, HTML and build trees out of Git. Avoid introducing global Qt state or a second owner for a render window.
- Add a focused regression under [Tests](Tests). Use temporary paths for settings, logs and documents. Do not write to a developer profile or upload private examples.
- If an external input changes during a task, recheck its revision before publishing. Report pending approvals and required checks accurately.

## Validate and hand off

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build --target ourpaint_ui_tests
ctest --test-dir build --output-on-failure --no-tests=error
git diff --check
git diff --cached --check
```

Use [CI.md](CI.md) for formatting, static analysis and host compatibility checks. For guide or public header changes run `python3 -B tools/test_docs.py` and `python3 tools/docs.py`. For navigation graphics run both modes in [Rendering.md](docs/Rendering.md).

Include the branch, base, test names, platform, remaining risks and links in the handoff. Distinguish compilation, offscreen behavior and visible host verification. Tie measurements to a revision and workload. Authors cannot supply their own required review. A failed or cancelled required job stays visible.
