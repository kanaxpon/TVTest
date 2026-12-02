# Native TVTest reference

`no-driver-96dpi.png` is an unmodified PrintWindow client capture of the native
Windows TVTest build at port commit 167eb9d6 (upstream source baseline
7e8551454fc718a68ef4e8cc4060b194c1862581). GUI assets/source remain GPL-2.0-or-later.
Fonts are not bundled; the image is rendered output, not a font file.

Evidence: https://github.com/kanaxpon/TVTest/actions/runs/46813636552

Configuration and capture metadata: `no-driver-96dpi.json`; requested window
800x450, client 786x436, 96 DPI. Explicit Status font Arial/-16/400, point size12.
Title-bar/default/fallback fonts were not overridden or enumerated.
No driver, DirectShow, preview, plugins or EPG reception were enabled. The image
contains no broadcast material or server information.

Visually inspected: native title bar and status items are present. This is a
reference for that configuration only. It is not a macOS parity assertion or
proof of matching fonts, other DPI settings, input behavior or Phase 2 completion.
Use identical client size/configuration when comparing; preserve color-space and
font differences as unresolved until measured, rather than widening tolerances.

Explicit macOS exception: keep this original capture unchanged. Exclude its
Windows caption/buttons when judging macOS chrome; the Mac title bar uses real
NSWindow controls. Compare the remaining TVTest client UI without redesign.
