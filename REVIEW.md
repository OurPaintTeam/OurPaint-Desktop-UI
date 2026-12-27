# Review guide

Review the diff against the target and trace one user action through the host boundary. Report the file, method, trigger, consequence and smallest verification. A severity needs an observable consequence. Put possible improvements apart from demonstrated defects. See [the integration review](IntegrationReview.md) for worked examples.

## Corrections that require judgment

| Pattern | Change and reason |
| --- | --- |
| Test a QObject type and cast again | Use one checked `if (auto *button = qobject_cast<QToolButton *>(widget))`. The target needs Q_OBJECT. |
| Infer a tab's own hidden flag from `isVisible()` | Check `!tab->isHidden()` for its own flag. For a drop target use effective visibility through its parents. |
| Hold a borrowed label translation forever | Register the binding or refresh it on language change and invalidate dependent widths. |
| Check a flag and clear it in a second branch | Use `std::exchange(pending_, false)` when the transition is one operation. Handle missing optional values explicitly. |
| Return after accepting an owning raw window | Acquire the window in a unique owner first. Release it once the container accepts it. Test rejection, replacement and teardown with QPointer. |
| Access a window after calling a host slot | Capture the document ID, bind a context and check a guarded window before further use. A synchronous slot can destroy the sender. |
| Return a reference from a clamp with temporary limits | Validate ordered bounds of the same type and store `std::clamp(value, low, high)` by value. |
| Treat `QRect::right()` as an exclusive edge | Use `x() + width()` for a half-open interval. Test widths 1, 2 and 3. |
| Use the normal icon color to look up disabled pixels | Resolve the effective tint first. Test two disabled colors, fractional DPR, on/off states and eviction. |
| Repaint a page for each animated frame | Measure source paints and container resizes. Bound any snapshot and release it on invalidation. |

## Before approval

- Compare mouse, menu and keyboard paths. Check disabled commands, text editing, shortcuts after a tab switch, cancellation and repeated signals.
- Verify model lifetime, accessibility text, keyboard focus, IME, translation, scale factors and RTL where affected. Check native windows in a visible host for platform-specific fixes.
- Recheck cold open, failed detach and deferred deletion. Test a host that rejects a request or deletes the receiver in its callback.
- Look for growing allocations or work proportional to the entire model in paint. Require a reproducible baseline for performance claims.
- Review class responsibilities and dependencies separately from the complexity threshold of 25 per function. Explain exceptions locally. Do not suppress a directory of findings.
- Inspect the final commit, test output and any changed workflow permissions. A green build alone cannot establish that a reported host defect is fixed.
