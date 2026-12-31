# Changelog

## Unreleased

### Host integration

- Include `<OurPaint/UI/UIManager.h>` and link `OurPaint::UI`. The existing build-tree include remains available. A parent project can build its own tests without enabling Qt Test for this library.
- The host binds a construction tree model per document and owns that model. A supplied render window transfers to the UI even if a lightweight editor rejects it.
- Treat detach as a request. Remove the source tab after the destination is ready. Undo and Redo shortcuts require explicit opt-in.
- Desktop Save As emits the existing path selection signal. Handle file writes and update document metadata in the host. Browser downloads retain their confirmation flow.

### Rendering and performance

- Tab labels, Close and New tab support keyboard focus. Left and Right move focus between labels. Space invokes the focused control.
- Project actions have localized hover hints and a keyboard menu. Equivalent list refreshes preserve inline rename and pending deletion.
- Project rows share a model and delegate. Toolbar overflow uses precomputed thresholds. Reordering tabs moves existing layout entries.
- Monochrome toolbar, menu and project icons follow the current theme and disabled color. The style reuses their alpha masks across color changes.
- Tab collapse and expansion can reuse a temporary image. Icon caching accounts for physical pixels and preserves multicolor icons.
- Palettes and path button variants compile from [style sources](docs/Styles.md). An optional [QRhiWidget navigation surface](docs/Rendering.md) is available for evaluation.

See the [integration guide](docs/Integration.md) for lifecycle and migration details.
