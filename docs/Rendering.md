# Rendering and ownership

## Document surface

Pass a newly created QWindow to `setMainEditorWindowRender`. The UI takes ownership. Replacing the render, clearing it or destroying its containing editor destroys the old window. Never reuse the same window in two containers. The desktop lightweight editor also takes ownership on rejection, including a zero document ID.

The host creates the rendering engine and keeps the model alive. A frame swap or a three-second timeout can end the wait for an uninitialized QOpenGLWindow. Use a host signal to identify the first frame with document geometry. A ready notification only describes the UI.

## Widget animation

The tab strip renders once into a transparent QPixmap in the GUI thread. Each frame draws the same pixels at a different offset. Reversing direction reuses that snapshot. Expansion allocates space before motion. Collapse releases space after motion. Focused editing, a drag, disabled animations or an oversized surface can skip capture. A resize, content, theme or DPR change cancels stale pixels.

The capture excludes the native document window. Keep overlays outside the native container or coordinate them with the host renderer.

## Experimental navigation background

The default path paints the tool navigation background with QPainter. A desktop build with Qt 6.7 or later, matching GuiPrivate headers and ShaderTools can opt into a QRhiWidget behind the controls.

```sh
cmake -S . -B build-rhi -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DOURPAINT_UI_EXPERIMENTAL_RHI=ON
cmake --build build-rhi --target ourpaint_navigation_tests
ctest --test-dir build-rhi -R navigation_layer --output-on-failure --no-tests=error
OURPAINT_TEST_RHI_API=opengl QT_QPA_PLATFORM=xcb xvfb-run -a ./build-rhi/Tests/ourpaint_navigation_tests
```

Set `OURPAINT_UI_RHI=1` before starting a host linked against that build. The runtime flag is read on creation. The layer ignores input, reuses geometry, updates uniforms on a changed surface and releases device-specific resources on teardown. A failed layer falls back to ordinary widget painting. Controls and the document remain independent.

The Null test checks resource handling. The Linux OpenGL test reads actual pixels after resize. Performance on target devices still needs measurement. Keep the default path on WebAssembly and with older Qt kits.
