// SPDX-License-Identifier: GPL-2.0-or-later
#include "ThemeDraw.h"
#include <cmath>
#include <memory>
#include <type_traits>

namespace TVTest::MacOS
{
namespace
{
using ColorSpacePtr = std::unique_ptr<std::remove_pointer_t<CGColorSpaceRef>, decltype(&CGColorSpaceRelease)>;
using GradientPtr = std::unique_ptr<std::remove_pointer_t<CGGradientRef>, decltype(&CGGradientRelease)>;

class GraphicsState
{
public:
	explicit GraphicsState(CGContextRef Context) : m_Context(Context) { CGContextSaveGState(Context); }
	~GraphicsState() { CGContextRestoreGState(m_Context); }
	GraphicsState(const GraphicsState &) = delete;
	GraphicsState &operator=(const GraphicsState &) = delete;
private:
	CGContextRef m_Context;
};

bool ValidRect(CGRect Rect)
{
	return std::isfinite(Rect.origin.x) && std::isfinite(Rect.origin.y)
		&& std::isfinite(Rect.size.width) && std::isfinite(Rect.size.height)
		&& Rect.size.width > 0 && Rect.size.height > 0
		&& std::isfinite(CGRectGetMaxX(Rect)) && std::isfinite(CGRectGetMaxY(Rect));
}

Theme::ThemeColor MidpointColor(const Theme::ThemeColor &First, const Theme::ThemeColor &Second)
{
	// Match the 1-coordinate-unit fallback in DrawUtil.cpp and Util.cpp's MixColor.
	return Theme::ThemeColor(
		(First.Red * 128 + Second.Red * 127) / 255,
		(First.Green * 128 + Second.Green * 127) / 255,
		(First.Blue * 128 + Second.Blue * 127) / 255);
}

bool DrawNormal(CGContextRef Context, CGRect Rect, const Theme::ThemeColor &First,
	const Theme::ThemeColor &Second, bool Horizontal)
{
	if ((Horizontal ? Rect.size.width : Rect.size.height) == 1)
		return DrawTheme(Context, Rect, Theme::SolidStyle(MidpointColor(First, Second)));

	ColorSpacePtr colorSpace(CGColorSpaceCreateWithName(kCGColorSpaceSRGB), CGColorSpaceRelease);
	if (!colorSpace)
		return false;
	const CGFloat components[] = {
		First.Red / 255.0, First.Green / 255.0, First.Blue / 255.0, 1,
		Second.Red / 255.0, Second.Green / 255.0, Second.Blue / 255.0, 1};
	GradientPtr gradient(CGGradientCreateWithColorComponents(colorSpace.get(), components, nullptr, 2), CGGradientRelease);
	if (!gradient)
		return false;

	GraphicsState state(Context);
	CGContextClipToRect(Context, Rect);
	const CGPoint start = Rect.origin;
	const CGPoint end = Horizontal ? CGPointMake(CGRectGetMaxX(Rect), Rect.origin.y)
		: CGPointMake(Rect.origin.x, CGRectGetMaxY(Rect));
	CGContextDrawLinearGradient(Context, gradient.get(), start, end, 0);
	return true;
}

bool ValidPixelContext(CGContextRef Context, CGRect Rect, CGFloat Scale)
{
	if (!Context || !ValidRect(Rect) || !std::isfinite(Scale) || Scale <= 0)
		return false;
	for (CGFloat value : {Rect.origin.x, Rect.origin.y, Rect.size.width, Rect.size.height}) {
		if (value != std::trunc(value))
			return false;
	}
	const auto transform = CGContextGetCTM(Context);
	// Do not silently draw a physical-pixel style through rotation, shear,
	// anisotropic scaling or fractional device-pixel translation.
	return transform.a == Scale && transform.d == -Scale && transform.b == 0 && transform.c == 0
		&& std::isfinite(transform.tx) && std::isfinite(transform.ty)
		&& transform.tx == std::trunc(transform.tx) && transform.ty == std::trunc(transform.ty);
}

}

bool DrawTheme(CGContextRef Context, CGRect Rect, const Theme::SolidStyle &Style)
{
	if (Context == nullptr || !ValidRect(Rect))
		return false;
	ColorSpacePtr colorSpace(CGColorSpaceCreateWithName(kCGColorSpaceSRGB), CGColorSpaceRelease);
	if (!colorSpace)
		return false;
	GraphicsState state(Context);
	// Original solid Fill converts to COLORREF and ignores RGBA's alpha.
	const CGFloat components[] = {Style.Color.Red / 255.0,
		Style.Color.Green / 255.0, Style.Color.Blue / 255.0, 1};
	CGContextSetFillColorSpace(Context, colorSpace.get());
	CGContextSetFillColor(Context, components);
	CGContextFillRect(Context, Rect);
	return true;
}

bool DrawTheme(CGContextRef Context, CGRect Rect, const Theme::GradientStyle &Style)
{
	using Direction = Theme::GradientDirection;
	if (Context == nullptr || !ValidRect(Rect) || Style.Type != Theme::GradientType::Normal
			|| Style.Color1.Alpha != 255 || Style.Color2.Alpha != 255)
		return false;
	const bool horizontal = Style.Direction == Direction::Horz || Style.Direction == Direction::HorzMirror;
	const bool mirrored = Style.Direction == Direction::HorzMirror || Style.Direction == Direction::VertMirror;
	if (!horizontal && Style.Direction != Direction::Vert && Style.Direction != Direction::VertMirror)
		return false;
	if (!mirrored)
		return DrawNormal(Context, Rect, Style.Color1, Style.Color2, horizontal);
	if ((horizontal ? Rect.size.width : Rect.size.height) == 1)
		return DrawTheme(Context, Rect, Theme::SolidStyle(MidpointColor(Style.Color1, Style.Color2)));

	// DrawUtil divides mirror gradients at an integer coordinate. The pixel
	// adapter makes this coordinate a physical pixel, including odd sizes.
	CGRect first = Rect, second = Rect;
	if (horizontal) {
		const CGFloat middle = std::trunc(Rect.origin.x + Rect.size.width / 2);
		first.size.width = middle - Rect.origin.x;
		second.origin.x = middle;
		second.size.width = CGRectGetMaxX(Rect) - middle;
	} else {
		const CGFloat middle = std::trunc(Rect.origin.y + Rect.size.height / 2);
		first.size.height = middle - Rect.origin.y;
		second.origin.y = middle;
		second.size.height = CGRectGetMaxY(Rect) - middle;
	}
	if (!ValidRect(first) || !ValidRect(second))
		return false;
	return DrawNormal(Context, first, Style.Color1, Style.Color2, horizontal)
		&& DrawNormal(Context, second, Style.Color2, Style.Color1, horizontal);
}
bool DrawThemePixels(CGContextRef Context, CGRect PixelRect, CGFloat BackingScale, const Theme::SolidStyle &Style)
{
	if (!ValidPixelContext(Context, PixelRect, BackingScale))
		return false;
	GraphicsState state(Context);
	CGContextScaleCTM(Context, 1 / BackingScale, 1 / BackingScale);
	return DrawTheme(Context, PixelRect, Style);
}

bool DrawThemePixels(CGContextRef Context, CGRect PixelRect, CGFloat BackingScale, const Theme::GradientStyle &Style)
{
	if (!ValidPixelContext(Context, PixelRect, BackingScale))
		return false;
	GraphicsState state(Context);
	CGContextScaleCTM(Context, 1 / BackingScale, 1 / BackingScale);
	return DrawTheme(Context, PixelRect, Style);
}

}
