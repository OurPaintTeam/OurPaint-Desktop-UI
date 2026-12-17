# Architecture

## Rendering host

`RenderHostWidget` provides the render area's background and layout margins. It owns one `QWindow` renderer and deletes the previous renderer when it is replaced. The editor page uses this interface for desktop and WebAssembly renderers.

The test `renderHostOwnsAndReplacesRenderWindows` verifies that replacing a render window destroys the old renderer. Passing a renderer through `UIManager` transfers ownership to the UI; the caller must not delete it afterward. The public contract is documented in `UIManager.h`.
