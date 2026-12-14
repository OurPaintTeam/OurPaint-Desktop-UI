#!/usr/bin/env bash
set -euo pipefail

repo=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
build_dir="${BUILD_DIR:-$repo/build-standalone-linux}"
output_dir="${OUTPUT_DIR:-$repo/dist-standalone}"
: "${QT_ROOT_DIR:?Set QT_ROOT_DIR to the Qt 6.4.3 gcc_64 kit}"
build_jobs=${BUILD_JOBS:-4}

cmake -S "$repo" -B "$build_dir" -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$QT_ROOT_DIR" -DBUILD_TESTING=ON
cmake --build "$build_dir" --parallel "$build_jobs"
LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s '-screen 0 1280x1024x24 +extension GLX -nolisten tcp' \
  ctest --test-dir "$build_dir" --output-on-failure --no-tests=error

work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
mkdir -p "$output_dir"
output_dir=$(cd "$output_dir" && pwd)
cd "$work"
cmake --install "$build_dir" --prefix "$work/AppDir/usr"

deploy=linuxdeploy-x86_64.AppImage
qt_plugin=linuxdeploy-plugin-qt-x86_64.AppImage
curl -fLS --retry 3 "https://github.com/linuxdeploy/linuxdeploy/releases/download/1-alpha-20251107-1/$deploy" -o "$deploy"
echo "c20cd71e3a4e3b80c3483cef793cda3f4e990aca14014d23c544ca3ce1270b4d  $deploy" | sha256sum --check
curl -fLS --retry 3 "https://github.com/linuxdeploy/linuxdeploy-plugin-qt/releases/download/1-alpha-20250213-1/$qt_plugin" -o "$qt_plugin"
chmod +x "$deploy" "$qt_plugin"
cp "$repo/Lib/Resources/Icons/EditorTopBar/Logo.svg" ourpaint.svg
cat > ourpaint.desktop <<'DESKTOP'
[Desktop Entry]
Type=Application
Name=OurPaint
Exec=OurPaintApp
Icon=ourpaint
Categories=Graphics;
Terminal=false
DESKTOP
install -Dm644 "$repo/LICENSE" AppDir/usr/share/doc/ourpaint/LICENSE
export QMAKE="$QT_ROOT_DIR/bin/qmake"
export EXTRA_PLATFORM_PLUGINS='libqoffscreen.so'
export EXTRA_QT_MODULES=svg
export APPIMAGE_EXTRACT_AND_RUN=1
export OUTPUT=OurPaint-linux-x86_64.AppImage
./"$deploy" --appdir AppDir --executable AppDir/usr/bin/OurPaintApp \
  --desktop-file ourpaint.desktop --icon-file ourpaint.svg --plugin qt --output appimage
test -x "$OUTPUT"

# Leave the toolchain environment before checking that the packaged demo starts.
status=0
env -u LD_LIBRARY_PATH -u QT_PLUGIN_PATH -u QT_QPA_PLATFORM_PLUGIN_PATH -u QML2_IMPORT_PATH \
  QT_QPA_PLATFORM=offscreen APPIMAGE_EXTRACT_AND_RUN=1 \
  timeout 12s "./$OUTPUT" || status=$?
if [ "$status" -ne 124 ]; then
  echo "The isolated AppImage did not stay running (exit $status)." >&2
  exit 1
fi
install -m755 "$OUTPUT" "$output_dir/$OUTPUT"
