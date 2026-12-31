# Checks and publication

The definitions in [CI](.github/workflows/ci.yml) and [working branch formatting](.github/workflows/format-working-branches.yml) are authoritative. [CONTRIBUTING.md](CONTRIBUTING.md) covers review and branch ownership.

## Triggers and status

| Event | Required work |
| --- | --- |
| Push to a working branch | Format only changed C++ lines. Refuse stale heads. For an open PR, attach a patch instead of committing to that branch. |
| PR into dev or main | Include an issue reference such as `Refs #42`. Check the change scope, formatting, public documentation and aggregate outcome. |
| Markdown, Doxyfile or site CSS only in a PR | The same common checks run. Compilers, platform tests and the shader job are explicitly skipped. |
| Code, workflow or generator changes | Run the complete platform matrix as well as common checks. |
| Merge queue and pushes to dev or main | Run the complete matrix on the resulting commit. |
| Successful main push | Publish the checked public HTML in the github-pages environment. |

The `ui-required` job always inspects [expected outcomes](tools/ci.py). Missing, failed, cancelled or unexpectedly skipped results block success. Test this job on a real PR before selecting it as a required check in branch rules. Workflow code does not grant approvals or change repository rules. A pull request cannot publish the stable site.

## Local formatting

Use clang-format 18 and its git-clang-format driver. Enable the optional repository hook with `git config --local core.hooksPath .githooks` when there is no existing hook manager. If one is installed, invoke [.githooks/pre-commit](.githooks/pre-commit) from it. The hook formats the staged diff and preserves unrelated edits. Check `git diff --cached` and `git diff` after partial staging. An initial commit has no comparison base.

```sh
git-clang-format-18 --binary clang-format-18 --style=file --diff origin/dev
git diff --check
git diff --cached --check
```

The formatter does not insert braces. Write them explicitly. The corresponding tidy check enforces them. Inspect a CI patch with `git apply --stat format.patch` and check it with `git apply --check format.patch` before applying.

## Analysis policy

Generate compile_commands.json with the [agent build commands](AGENTS.md). CI runs the Linux analysis on library and test translation units, with the header filter anchored in this checkout. Third-party headers and generated sources in build directories stay outside the filter. Inspect the complete `clang-tidy` artifact for review findings.

```sh
python3 tools/check_tidy.py clang-tidy-18
run-clang-tidy-18 -p build -j 3 '/(Lib|Tests)/.*\.cc$'
```

[The profile](.clang-tidy) selects 13 checks. [The policy test](tools/check_tidy.py) verifies the list and expects a failing diagnostic for each blocking category.

| Blocking check | Reason |
| --- | --- |
| `clang-analyzer-core.NullDereference` | Missing object or owner guard |
| `clang-analyzer-core.DivideZero` | Invalid layout or scaling divisor |
| `bugprone-dangling-handle` | View outlives its backing storage |
| `bugprone-use-after-move` | Access after ownership transfer |
| `cppcoreguidelines-virtual-class-destructor` | Unsafe polymorphic destruction |
| `readability-braces-around-statements` | Ambiguous control flow |
| `readability-else-after-return` | Unnecessary nesting after exit |

The advisory checks are `readability-function-cognitive-complexity` (threshold 25), `readability-identifier-naming`, `readability-magic-numbers`, `performance-unnecessary-copy-initialization`, `modernize-use-override` and `modernize-use-nullptr`. Inspect macro expansions before attributing complexity to handwritten code. Qt Test's `_data` convention is intentional. Avoid blanket suppressions.

## Platform coverage

- Run CTest with zero tests treated as failure. Linux GCC and Windows MSVC use Qt 6.4.3. MinGW, LLVM-MinGW and Apple Silicon use 6.8.3. The Apple job selects Xcode 16.4 on macOS 15.
- Link and run with static Qt 6.8.3 on Linux GCC, Windows MSVC and MinGW. The independent Linux parent project disables Qt Test discovery.
- Linux repeats the tab snapshot, project list, compiled button and icon tests at 125%, 150% and 200%. The mixed-screen fixture supplies its own pair of 100% and 125% displays and isolates their ratios from the outer scale.
- Linux sanitizers check addresses, leaks and undefined behavior. Linux software OpenGL verifies three QRhi framebuffer sizes and colors. Neither job validates native presentation on the user's GPU.
- WebAssembly links the external consumer and opens its generated page in headless Chrome. The page reports success after manager creation, SVG decoding and teardown. Windows sanitizer and physical multi-monitor checks need separate evidence. See [the review](IntegrationReview.md) for platform limitations.

## Documentation pipeline

Run `python3 -B tools/test_ci.py`, `python3 -B tools/test_docs.py` and `python3 tools/docs.py`. The [Doxygen configuration](docs/Doxyfile) consumes a public allowlist. The builder checks source paths, generated pages, local anchors and assets. It does not crawl external URLs. Agent, contributor, review, CI and code-style instructions stay outside this allowlist.

PR and dev builds store a versioned HTML artifact for 14 days. The main workflow requires GitHub Pages configured with GitHub Actions as its source and a permitted github-pages deployment environment. Only the publish job receives Pages write and OIDC permissions. Its output is the authoritative deployed URL. Check deployment separately from compilation.
