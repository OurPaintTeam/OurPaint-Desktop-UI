# C++ style

[.clang-format](.clang-format) and [.clang-tidy](.clang-tidy) are executable policy. Use LLVM 18 for the CI result and [CI.md](CI.md) for commands. Introduce project conventions in changed code. Keep broad mechanical migration separate.

## Names and structure

| Item | Convention | Example |
| --- | --- | --- |
| Class, struct, enum, enumerator | PascalCase | `ActionId::SaveDocument` |
| Function, method, parameter, local | lowerCamelCase | `setDocumentActionEnabled`, `documentId` |
| Private member | lowerCamelCase with trailing underscore | `activeTab_` |
| Constants | lowerCamelCase for local values, uppercase for established metric groups | `maxCacheBytes`, `DOCUMENT_TAB_SPACING` |
| Public namespace and build target | Keep the C++ name separate from the CMake alias | `UI::UIManager`, `OurPaint::UI` |

Use C++20 with the Google base, four spaces, no tabs and a 160-column cap. Break calls into meaningful groups before they are hard to scan. Use one argument per line for long lists and lead wrapped conditions with their operator. Prefer `QWidget *parent` and `const QSize &size` in new code. Keep existing consistent alignment when editing a file. The formatter can infer existing pointer spacing.

## Control flow and lifetime

```cpp
void Session::select(DocumentID documentId) {
    if (documentId == 0) {
        return;
    }
    const auto changed = std::exchange(activeId_, documentId) != documentId;
    if (changed) {
        emit selected(documentId);
    }
}
```

Write braces even around a single statement. Return early on invalid input. Name a unit or limit where the meaning matters. Initialize scalar members. Use `explicit` for converting constructors, `override` for virtual overrides, `nullptr`, scoped resources and `[[nodiscard]]` when dropping a result is an error. Prefer a value over a view that can outlive its storage.

## Qt and styles

- Keep signal connections scoped to an owner. Guard reentrant paths and treat model indices as stale after reset.
- Register live text with the translation manager. Use stable IDs for dispatch and object naming. Never use translated labels as new command identifiers.
- Put new dimensions in a component metric or typed variant, and colors in palette roles. See [Styles.md](docs/Styles.md). Do not parse style text during paint.
- Keep generated code, third-party sources and unrelated whitespace out of a behavior change. Use [the review guide](REVIEW.md) for changes the formatter cannot decide.
