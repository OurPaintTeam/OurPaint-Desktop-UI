# Architecture

## Rendering host

`PainterWidget` provides the render area's background and layout margins; it does not draw the grid. It owns one renderer at a time, either a `QOpenGLWidget` or a `QWindow`, and deletes the previous renderer when it is replaced. This lets the editor page use either renderer type without changing its layout or rendering logic.

The test `painterOwnsAndReplacesRenderWindows` checks replacement in both directions and verifies that the old renderer is destroyed. Passing a renderer through `UIManager` transfers ownership to the UI; the caller must not delete it afterward. The public contract is documented in `UIManager.h`.
