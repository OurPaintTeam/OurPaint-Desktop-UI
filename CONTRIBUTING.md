# Contributing to OurPaint Desktop UI

## Main branches

- `dev` is the integration branch. Start normal work from `dev` and open its pull request back into `dev`.
- `main` is the stable branch. Promote reviewed, tested changes from `dev` to `main` using a pull request.
- Do not push directly to `dev` or `main`. Both branches are protected; use a pull request and follow its review and check requirements.

## Working branches

Use one branch per issue. Name new branches `<type>/<issue-number>-<short-slug>`. Use lowercase ASCII letters (`a`–`z`) and digits, a slash after the type, and hyphens (`-`) between words. Do not use uppercase letters, spaces, or underscores:

| Prefix | Use for | Example |
| --- | --- | --- |
| `fix/` | Bug fixes and regressions | `fix/42-window-focus` |
| `feature/` | New functionality or interface improvements | `feature/43-tools-panel` |
| `test/` | Test coverage, reproductions, or isolated platform checks | `test/44-macos-smoke` |
| `build/` | CMake, dependencies, packaging, or CI changes | `build/45-qt-matrix` |

These prefixes group branches; they are not directories in the source tree. If a fix depends on code in an in-flight feature branch, branch from that feature and target it in the PR. The feature PR still goes into `dev`.

## From issue to merge

1. **Open or reuse a GitHub issue.** Record the problem or goal and how to verify the result.
2. **Create the working branch.** Keep it focused on that issue and name it using the convention above.
3. **Open and link the PR.** Use `Refs #42` in the description for a PR targeting `dev` or a feature branch. If a PR into the default branch `main` delivers the fix, use `Closes #42` to close the issue on merge. GitHub does not apply closing keywords on PRs into non-default branches.
4. **Describe verification.** State what changed, what you tested, and any limits. For UI changes, include a screenshot or brief recording when it helps review.
5. **Request review.** Start as Draft if unfinished. Mark it Ready for review when ready, address feedback, and wait for the required approval and checks before merging.

## Cross-platform changes

When planning, implementing, and reviewing changes, consider **Windows, Linux, macOS, and WebAssembly (running in a browser)**. A pass on one platform does not establish compatibility on the others.

- Keep shared code platform-neutral. Isolate platform-specific behavior behind a platform implementation or a scoped build guard. If a capability is unavailable on a target, keep that target buildable and document the limitation or fallback.
- Check the affected behavior on the relevant targets. Window management, keyboard shortcuts, file dialogs, and native integrations may behave differently. For browser-facing changes, distinguish a WebAssembly compile from running the application in a browser.
- In the PR, state which platforms were built or tested, how they were tested, and which remain unverified. For documentation-only changes, platform testing is not required.

## Review and release

- See [the agent guide](AGENTS.md), [C++ style](CODE_STYLE.md), [review cases](REVIEW.md) and [CI policy](CI.md). Consult the base branch's [code owners](.github/CODEOWNERS) for reviewer routing. An automated review supplies feedback. It cannot provide a required owner's approval.
- Keep a working branch current without rewriting shared history. Before review, check the exact head, the linked issue, documentation, tests, and host impact. If a change arrives during review, recheck the diff and any dismissed approvals. When the author is the only eligible reviewer, leave the protected PR pending for an authorized human resolution.
- Prefer squash for a completed topic into dev. For a reviewed dev to main release, preserve ancestry with a merge commit where the target permits it. Follow the active queue and repository rules. Never bypass them to change merge strategy.
- Link release notes to the tested revision. Use [CHANGELOG.md](CHANGELOG.md) for user-visible changes, migration and known limitations. Close a host issue only after verifying its stated behavior.
- For a documentation-only change, verify the links and build the public HTML. Internal contributor guides do not appear in the generated site.
