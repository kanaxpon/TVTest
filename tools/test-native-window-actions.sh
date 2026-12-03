#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
# Explicit desktop integration test; not part of unattended CTest.
set -euo pipefail

if [[ $# -gt 1 || $(uname -s) != Darwin ]]; then
  echo "Usage: $0 [configured-build-directory] (macOS only)" >&2
  exit 2
fi
build_dir=$(cd "${1:-build/debug}" && pwd)
executable="$build_dir/tvtest-native-window-tests"
if [[ ! -x "$executable" ]]; then
  echo "Build tvtest-native-window-tests first: $build_dir" >&2
  exit 2
fi
# A fresh directory prevents a previous PASS from masking a failed launch.
output_dir=$(mktemp -d "$build_dir/native-window-actions.XXXXXX")
bundle="$output_dir/TVTestNativeWindowTests.app"
mkdir -p "$bundle/Contents/MacOS"
cp "$executable" "$bundle/Contents/MacOS/tvtest-native-window-tests"
cat > "$bundle/Contents/Info.plist" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>CFBundleExecutable</key><string>tvtest-native-window-tests</string>
<key>CFBundleIdentifier</key><string>org.tvtest.port.native-window-tests</string>
<key>CFBundleName</key><string>TVTest Native Window Tests</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>NSHighResolutionCapable</key><true/>
<key>NSPrincipalClass</key><string>NSApplication</string>
</dict></plist>
PLIST
echo "Desktop action test artifacts: $output_dir"
# Launch Services supplies the normal foreground application context. The
# executable bounds its animation waits and writes a separate result file;
# open's exit code alone does not report whether its tests succeeded.
open -n -W "$bundle" --args "$output_dir/window.png" --window-actions
if [[ ! -f "$output_dir/window.png.result" ]]; then
  echo "Native action test produced no result" >&2
  exit 1
fi
result=$(cat "$output_dir/window.png.result")
echo "Native action test: $result"
case "$result" in
  PASS) exit 0 ;;
  SKIP) exit 77 ;;
  *) exit 1 ;;
esac
