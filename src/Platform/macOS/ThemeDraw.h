// SPDX-License-Identifier: GPL-2.0-or-later
#ifndef TVTEST_MACOS_THEME_DRAW_H
#define TVTEST_MACOS_THEME_DRAW_H

#include "../../ThemeGradient.h"
#include "../../ThemeBorder.h"
#include "../../ThemeStyle.h"
#include <CoreGraphics/CoreGraphics.h>
#include <CoreText/CoreText.h>
#include <string_view>

namespace TVTest::MacOS
{
	// Low-level rectangles use the current context's units and y-down axes.
	// For resolved Style values use DrawThemePixels. Context is borrowed.
	bool DrawTheme(CGContextRef Context, CGRect Rect, const Theme::SolidStyle &Style);
	// Normal blends alpha per stripe as in DrawUtil. Alpha Normal/Interlaced
	// require integer coordinates/extents within GDI int range. Glossy and
	// Interlaced ignore input alpha. Unknown styles return false without drawing.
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
	struct ThemeTextMetrics
	{
		double Width = 0;
		CGFloat Ascent = 0;
		CGFloat Descent = 0;
		CGFloat Leading = 0;
	};
	// Untruncated CoreText line metrics, in the same physical-pixel units as
	// DrawThemeTextPixels. Not GDI TEXTMETRIC / an integer widget height.
	// Same NUL/control/UTF-16 rules. Empty text gives zeros. Failure preserves
	// output; Font is borrowed and no graphics context is touched.
	bool MeasureThemeTextPixels(CTFontRef Font, std::u16string_view Text, ThemeTextMetrics *Metrics);

	struct ThemeTextOptions
	{
		bool HorizontalCenter = false;
		bool EndEllipsis = true;
	};
	// Initial single-line text boundary, not a general DrawText replacement.
	// Font is borrowed and sized in physical pixels; no implicit font selection.
	// Uses y-down, pixel-aligned CTM as above, vertical centering and literal &.
	// Text ends at its first NUL. Controls/newlines and malformed UTF-16 are
	// rejected without drawing. Solid/gradient foregrounds ignore input alpha.
	// End ellipsis uses three periods and retains at least the first composed
	// cluster before clipping. Windows font metrics/word-level parity remain unverified.
	bool DrawThemeTextPixels(CGContextRef Context, CGRect PixelRect, CGFloat BackingScale,
		const Theme::ForegroundStyle &Style, CTFontRef Font, std::u16string_view Text,
		ThemeTextOptions Options = {});
}

#endif
