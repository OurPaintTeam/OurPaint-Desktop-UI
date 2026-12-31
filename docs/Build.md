# Building and testing

Use CMake 3.22+, a C++20 compiler and Qt 6.4+ with Widgets, OpenGL, Svg and LinguistTools. Standalone desktop tests also use Qt Test. A regular library build does not use Doxygen.

## Desktop

Build the static UI library:

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/Qt/kit
cmake --build build --config Release --target ourpaint_ui
```

## Static Qt

`ourpaint_ui` is always a static library. To link it into an executable that uses static Qt, use a **static Qt kit** and enable `OURPAINT_STATIC_BUILD`. This mode supports Linux and Windows (MSVC, MinGW, and LLVM-MinGW). Use the same compiler and architecture that were used to build the Qt kit. For MSVC, build Qt with `-static -static-runtime`.

```sh
cmake -S . -B build-static -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/path/to/static/Qt -DOURPAINT_STATIC_BUILD=ON -DBUILD_TESTING=ON
cmake --build build-static --target ourpaint_ui_tests
ctest --test-dir build-static -C Release --output-on-failure --no-tests=error
```

Run the commands in an x64 Developer Command Prompt for MSVC, or put your MinGW or LLVM-MinGW compiler on `PATH` and select it with `-DCMAKE_CXX_COMPILER` if needed. The test executable verifies that the static UI library links and starts. The host builds separately. Static Qt does not remove dependencies on operating-system libraries.

## WebAssembly

Use a [Qt for WebAssembly kit and its matching Emscripten SDK](https://doc.qt.io/qt-6.5/wasm.html). Configure with the kit's `qt-cmake` (`qt-cmake.bat` on Windows):

```sh
/path/to/qt-wasm/bin/qt-cmake -S . -B build-wasm
cmake --build build-wasm --target ourpaint_ui
```

Emscripten sets the CMake variable `EMSCRIPTEN`. When it is set, the library selects its Web-specific sources and exports the C++ macro `OURPAINT_WASM` to targets linked against `OurPaint::UI`. Do not pass either as a manual substitute for the WebAssembly toolchain. This builds only a static library. The host application supplies its own executable entry point and browser page. Its public UI entry point is still `UI::UIManager`. For browser downloads, call `showDownloadDialog()` and start the download in the host only on `documentDownloadConfirmed`. Canceling or dismissing the dialog emits `documentDownloadCancelled` instead.

### Static MSVC parent

For a Qt kit built with `-static -static-runtime`, set the runtime in the **parent** before creating its targets. Match all linked C++ objects with /MT for Release and /MTd for Debug. A child directory setting cannot configure its parent. Keep the existing runtime when using shared Qt.

```cmake
cmake_minimum_required(VERSION 3.22)
if(OURPAINT_STATIC_BUILD)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()
project(MyApp LANGUAGES CXX)
add_subdirectory(third_party/UI)
```

See the [independent consumer](../Tests/Consumer/CMakeLists.txt) for the platform plugin and test setup.

## Run the parent application smoke test

```sh
cmake -S Tests/Consumer -B build-consumer -DBUILD_TESTING=ON
cmake --build build-consumer --config Release
ctest --test-dir build-consumer -C Release --output-on-failure --no-tests=error
```

This separate project disables Qt Test discovery and checks the public header, linking, manager lifetime and the surrounding application's theme. For workload measurements, build the optional `ourpaint_ui_benchmark` target and pass an item count from 1 to 10000.

## Build the reference offline

From the repository root run `python3 tools/docs.py` with Python 3.10+ and Doxygen 1.9.8. Open `build/docs/html/index.html` in a browser. Generation uses selected Markdown pages and the public API declarations. It needs no Qt installation. Source links refer to the revision used to build the guide.
