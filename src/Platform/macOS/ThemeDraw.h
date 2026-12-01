// SPDX-License-Identifier: GPL-2.0-or-later
#ifndef TVTEST_MACOS_THEME_DRAW_H
#define TVTEST_MACOS_THEME_DRAW_H

#include "../../ThemeGradient.h"
#include "../../ThemeBorder.h"
#include "../../ThemeStyle.h"
#include <CoreGraphics/CoreGraphics.h>

namespace TVTest::MacOS
{
	// Low-level rectangles use the current context's units and y-down axes.
	// For resolved Style values use DrawThemePixels. Context is borrowed.
	bool DrawTheme(CGContextRef Context, CGRect Rect, const Theme::SolidStyle &Style);
	// Normal requires opaque colors. Glossy follows the original COLORREF
	// path and ignores alpha. Interlaced also ignores alpha and requires integer
	// coordinates/extents within GDI int range. Unknown styles return false
	// without drawing; integer geometry follows DrawUtil.cpp.
	bool DrawTheme(CGContextRef Context, CGRect Rect, const Theme::GradientStyle &Style);
	// Resolved Style values are integer physical pixels. The borrowed context
	// must have a pixel-aligned, y-down CTM matching BackingScale. This adapter
	// keeps mirror division and one-pixel fallback on the physical pixel grid.
	bool DrawThemePixels(CGContextRef Context, CGRect PixelRect, CGFloat BackingScale, const Theme::SolidStyle &Style);
	bool DrawThemePixels(CGContextRef Context, CGRect PixelRect, CGFloat BackingScale, const Theme::GradientStyle &Style);
	// Resolve each border width using DPI. Update PixelRect to the remaining
	// interior only on success; it may be inverted if widths exceed the extent,
	// as in the original SubtractBorderRect. None leaves it unchanged.
	bool DrawThemeBorderPixels(CGContextRef Context, CGRect *PixelRect, CGFloat BackingScale,
		const Theme::BorderStyle &Style, int DPI);
	bool DrawThemePixels(CGContextRef Context, CGRect PixelRect, CGFloat BackingScale, const Theme::FillStyle &Style);
	// Draw the DPI-resolved border, then fill the remaining interior. Unsupported
	// styles are rejected before drawing. PixelRect changes only on success.
	// Empty/inverted interiors have no fill pixels; the border still succeeds.
	bool DrawThemeBackgroundPixels(CGContextRef Context, CGRect *PixelRect, CGFloat BackingScale,
		const Theme::BackgroundStyle &Style, int DPI);
}

#endif
