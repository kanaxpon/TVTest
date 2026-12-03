#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
# Native arm64 validation, reused by CI and local diagnostics. No retries.
set -euo pipefail
case "${1:-}" in
  Debug) configuration=Debug; build_dir=build/debug ;;
  Release) configuration=Release; build_dir=build/release ;;
  *) echo 'Usage: bash tools/ci-macos.sh Debug|Release' >&2; exit 2 ;;
esac
cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.."
test "$(uname -m)" = arm64
cmake -S . -B "$build_dir" -DCMAKE_BUILD_TYPE="$configuration" \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=13.3
cmake --build "$build_dir" --parallel 3 2>&1 | tee "$build_dir/build.log"
file "$build_dir/tvtest-tsinspect"
test "$(lipo -archs "$build_dir/tvtest-tsinspect")" = arm64
ctest --test-dir "$build_dir" --output-on-failure
xcrun clang++ --analyze -std=c++20 -DLIBISDB_CHAR_IS_UTF8 -I"$build_dir/vendor/LibISDB" tools/tsinspect.cpp -o "$build_dir/tsinspect.plist"
xcrun clang++ --analyze -std=c++20 -DLIBISDB_CHAR_IS_UTF8 -I"$build_dir/vendor/LibISDB" "$build_dir/vendor/LibISDB/LibISDB/Base/FileStreamPOSIX.cpp" -o "$build_dir/file-stream-posix.plist"
xcrun clang++ --analyze -std=c++20 -Isrc src/Platform/macOS/ThemeDraw.cpp -o "$build_dir/theme-draw.plist"
xcrun clang++ --analyze -std=c++20 -Isrc src/Platform/macOS/IniInput.cpp -o "$build_dir/ini-input.plist"
xcrun clang++ --analyze -std=c++20 -Isrc src/Platform/macOS/ThemeFont.cpp -o "$build_dir/theme-font.plist"
xcrun clang++ --analyze -fobjc-arc -std=c++20 -Isrc src/Platform/macOS/NativeWindow.mm -o "$build_dir/native-window.plist"
xcrun clang++ --analyze -fobjc-arc -std=c++20 -Isrc tests/native_window.mm -o "$build_dir/native-window-test.plist"
for spec in style_scaling:style-scaling theme_values:theme-values style_parsing:style-parsing \
  ini_parsing:ini-parsing style_entries:style-entries settings_parsing:settings-parsing \
  style_layout:style-layout color_scheme_file:color-scheme-file color_scheme_load:color-scheme-load \
  color_scheme_settings:color-scheme-settings color_scheme_data:color-scheme-data \
  color_scheme_fallback:color-scheme-fallback theme_parsing:theme-parsing \
  theme_input:theme-input ini_input:style-input theme_text:theme-text font_metrics:font-metrics font_settings:font-settings font_size:font-size settings_integer:settings-integer status_layout:status-layout menu_defaults:menu-defaults theme_font:theme-font-test; do
  source_name=${spec%%:*}
  report_name=${spec#*:}
  xcrun clang++ --analyze -std=c++20 -Isrc "tests/$source_name.cpp" -o "$build_dir/$report_name.plist"
done
