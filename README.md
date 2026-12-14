# OurPaint Desktop UI

`OurPaint::UI` is a static Qt Widgets library. `OurPaintApp` hosts the demo controller, ten sample documents, per-document history, settings persistence and an OpenGL grid. The host receives requests for saving, exporting and opening scripts. The demo does not serialize project data or execute scripts.

See the [architecture review](Architecture.md) for ownership, action routing, settings, rendering and Qt 6.12 references.

## Build and test

Use C++20, CMake 3.22 or newer and a Qt 6 kit with Widgets, OpenGLWidgets, SVG, Linguist Tools and Test. CMake declares Qt 6.4 as the minimum. Set `CMAKE_PREFIX_PATH` to your Qt kit if it is outside the default search paths.

```sh
cmake -S . -B Build -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build Build --parallel
ctest --test-dir Build --output-on-failure
```

With a multi-configuration generator, select the build configuration with `--config Debug` and pass `-C Debug` to CTest. To build only the reusable library, use `cmake --build Build --target ourpaint_ui`.

| Target | Coverage |
| --- | --- |
| `OurPaintUiTests` | Widgets, tab interactions, responsive layout, action bindings, shortcuts, menus, localization, styling, notifications and file inputs |
| `OurPaintAppTests` | Controller validation, settings persistence, logging, history, detached editors, document state and grid rendering |

CTest uses Qt's offscreen platform. To save widget captures, set `OURPAINT_PREVIEWS` to an existing writable directory. To check a different scale, set `QT_SCALE_FACTOR` before running CTest. In a desktop session, run `OurPaintAppTests controllerKeepsHistoryAcrossWindows` without `-platform offscreen` to verify OpenGL framebuffers on detach and return. Native tests briefly show the application windows.

## Standalone Windows executable

Run the following in PowerShell with CMake, MinGW and Ninja installed:

```powershell
.\Scripts\BuildStatic.ps1 -RunTests
```

The script downloads Qt 6.11.0 Base, SVG and Linguist sources from an official Qt mirror, verifies their SHA-256 hashes, and builds static Release libraries with a static C++ runtime. The first build takes longer; later runs reuse the sources and compiled dependencies. It prefers MinGW and Ninja from the Qt installation found through `qmake.exe` on `PATH`. Override tool discovery with `-MingwBin 'C:/Tools/mingw/bin' -NinjaPath 'C:/Tools/ninja.exe'`; use `-Jobs 4` to limit parallel compilation.

The result is `Build/Static/Standalone/OurPaintApp.exe`. Copy this file to distribute the application. Qt, its Windows/SVG/GIF plugins, fonts, icons, animations and translations are embedded. The executable uses Windows system DLLs; Qt and compiler DLLs are not required alongside it. The script checks the executable's DLL imports and the contents of the standalone folder before reporting success.

For an existing static Qt kit, configure with `-DOURPAINT_STATIC_BUILD=ON -DCMAKE_PREFIX_PATH=<static-qt-prefix>` and use a compiler compatible with that kit. This option rejects shared Qt kits, links MinGW runtimes statically, and selects the static MSVC runtime. The Qt kit must also have been built with a static runtime. Static installation skips `windeployqt`.
