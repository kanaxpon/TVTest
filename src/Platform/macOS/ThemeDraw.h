// SPDX-License-Identifier: GPL-2.0-or-later
#ifndef TVTEST_MACOS_THEME_DRAW_H
#define TVTEST_MACOS_THEME_DRAW_H

#include "../../ThemeGradient.h"
#include <CoreGraphics/CoreGraphics.h>

namespace TVTest::MacOS
{
	// Rectangles use TVTest's top-left logical coordinates. The caller supplies
	// the y-down CTM and backing scale; the context is borrowed, never retained.
	bool DrawTheme(CGContextRef Context, CGRect Rect, const Theme::SolidStyle &Style);
	// Initial backend: opaque Normal gradients only. Unsupported styles return
	// false without drawing, so callers cannot mistake a fallback for fidelity.
	bool DrawTheme(CGContextRef Context, CGRect Rect, const Theme::GradientStyle &Style);
}

#endif
