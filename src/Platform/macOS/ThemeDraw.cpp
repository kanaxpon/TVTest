// SPDX-License-Identifier: GPL-2.0-or-later
// Border and gradient geometry adapted from Theme.cpp / DrawUtil.cpp,
// Copyright(c) 2008-2020 DBCTRADO.
#include "ThemeDraw.h"
#include "../../StyleScaling.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <memory>
#include <string>
#include <type_traits>

namespace TVTest::MacOS
{
namespace
{
using ColorSpacePtr = std::unique_ptr<std::remove_pointer_t<CGColorSpaceRef>, decltype(&CGColorSpaceRelease)>;
template<typename T>
using CFPtr = std::unique_ptr<std::remove_pointer_t<T>, decltype(&CFRelease)>;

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

bool SupportedGradient(const Theme::GradientStyle &Style)
{
	using Direction = Theme::GradientDirection;
	return (Style.Type == Theme::GradientType::Normal
			|| Style.Type == Theme::GradientType::Glossy || Style.Type == Theme::GradientType::Interlaced)
		&& (Style.Direction == Direction::Horz || Style.Direction == Direction::Vert
			|| Style.Direction == Direction::HorzMirror || Style.Direction == Direction::VertMirror);
}

// Interlaced and alpha blending use integer-coordinate stripes, as in GDI.
// Keep its coordinates and extents representable before converting to int.
bool ValidStripeRect(CGRect Rect)
{
	if (!ValidRect(Rect) || Rect.size.width > (std::numeric_limits<int>::max)()
			|| Rect.size.height > (std::numeric_limits<int>::max)())
		return false;
	for (CGFloat value : {Rect.origin.x, Rect.origin.y, Rect.size.width, Rect.size.height, CGRectGetMaxX(Rect), CGRectGetMaxY(Rect)}) {
		if (value != std::trunc(value) || value < (std::numeric_limits<int>::min)()
				|| value > (std::numeric_limits<int>::max)())
			return false;
	}
	return true;
}

bool NeedsStripes(const Theme::GradientStyle &Style)
{
	return Style.Type == Theme::GradientType::Interlaced || (Style.Type == Theme::GradientType::Normal
		&& (Style.Color1.Alpha != 255 || Style.Color2.Alpha != 255));
}

bool SupportedFillRect(CGRect Rect, const Theme::FillStyle &Style)
{
	return Style.Type != Theme::FillType::Gradient || !NeedsStripes(Style.Gradient) || ValidStripeRect(Rect);
}

bool SupportedFill(const Theme::FillStyle &Style)
{
	switch (Style.Type) {
	case Theme::FillType::None:
	case Theme::FillType::Solid:
		return true;
	case Theme::FillType::Gradient:
		return SupportedGradient(Style.Gradient);
	}
	return false;
}

GradientPtr CreateGradient(const Theme::ThemeColor &First, const Theme::ThemeColor &Second)
{
	ColorSpacePtr colorSpace(CGColorSpaceCreateWithName(kCGColorSpaceSRGB), CGColorSpaceRelease);
	if (!colorSpace)
		return GradientPtr(nullptr, CGGradientRelease);
	const CGFloat components[] = {
		First.Red / 255.0, First.Green / 255.0, First.Blue / 255.0, 1,
		Second.Red / 255.0, Second.Green / 255.0, Second.Blue / 255.0, 1};
	GradientPtr gradient(CGGradientCreateWithColorComponents(colorSpace.get(), components, nullptr, 2), CGGradientRelease);
	return gradient;
}

bool DrawNormal(CGContextRef Context, CGRect Rect, const Theme::ThemeColor &First,
	const Theme::ThemeColor &Second, bool Horizontal)
{
	if ((Horizontal ? Rect.size.width : Rect.size.height) == 1)
		return DrawTheme(Context, Rect, Theme::SolidStyle(MidpointColor(First, Second)));

	const auto gradient = CreateGradient(First, Second);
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

// Caller has validated integer stripe geometry. An empty clip is a no-op.
bool GetVisibleStripes(CGContextRef Context, CGRect Rect, bool Horizontal, int &Begin, int &End)
{
	Begin = End = 0;
	const auto clipped = CGRectIntersection(Rect, CGContextGetClipBoundingBox(Context));
	if (CGRectIsNull(clipped) || CGRectIsEmpty(clipped))
		return true;
	if (!ValidRect(clipped))
		return false;
	const int extent = static_cast<int>(Horizontal ? Rect.size.width : Rect.size.height);
	const CGFloat origin = Horizontal ? Rect.origin.x : Rect.origin.y;
	Begin = static_cast<int>(std::clamp(std::floor((Horizontal ? CGRectGetMinX(clipped)
		: CGRectGetMinY(clipped)) - origin), CGFloat(0), CGFloat(extent)));
	End = static_cast<int>(std::clamp(std::ceil((Horizontal ? CGRectGetMaxX(clipped)
		: CGRectGetMaxY(clipped)) - origin), CGFloat(0), CGFloat(extent)));
	return true;
}

bool DrawAlphaNormal(CGContextRef Context, CGRect Rect, const Theme::ThemeColor &First,
	const Theme::ThemeColor &Second, bool Horizontal)
{
	if (First.Alpha == 255 && Second.Alpha == 255)
		return DrawNormal(Context, Rect, First, Second, Horizontal);
	if (!ValidStripeRect(Rect))
		return false;
	if (First.Alpha == 0 && Second.Alpha == 0)
		return true;
	int begin = 0, end = 0;
	if (!GetVisibleStripes(Context, Rect, Horizontal, begin, end))
		return false;
	if (begin == end)
		return true;
	const int extent = static_cast<int>(Horizontal ? Rect.size.width : Rect.size.height);
	const auto gradient = CreateGradient(First, Second);
	if (!gradient)
		return false;
	GraphicsState state(Context);
	CGContextClipToRect(Context, Rect);
	CGContextSetBlendMode(Context, kCGBlendModeNormal);
	const CGPoint start = Rect.origin;
	const CGPoint finish = Horizontal ? CGPointMake(CGRectGetMaxX(Rect), Rect.origin.y)
		: CGPointMake(Rect.origin.x, CGRectGetMaxY(Rect));
	for (int pos = begin; pos < end; ++pos) {
		// DrawUtil::BlendAlpha uses both endpoints, with a mean for one pixel.
		const int alpha = extent == 1 ? (First.Alpha + Second.Alpha) / 2
			: static_cast<int>((std::int64_t(First.Alpha) * (extent - 1 - pos)
				+ std::int64_t(Second.Alpha) * pos) / (extent - 1));
		if (alpha == 0)
			continue;
		GraphicsState stripe(Context);
		CGContextClipToRect(Context, Horizontal ? CGRectMake(Rect.origin.x + pos, Rect.origin.y, 1, Rect.size.height)
			: CGRectMake(Rect.origin.x, Rect.origin.y + pos, Rect.size.width, 1));
		CGContextSetAlpha(Context, alpha / 255.0);
		if (extent == 1) {
			if (!DrawTheme(Context, Rect, Theme::SolidStyle(MidpointColor(First, Second))))
				return false;
		} else {
			CGContextDrawLinearGradient(Context, gradient.get(), start, finish, 0);
		}
	}
	return true;
}

bool DrawInterlaced(CGContextRef Context, CGRect Rect, const Theme::GradientStyle &Style, bool Horizontal, bool Mirrored)
{
	if (!ValidStripeRect(Rect))
		return false;
	// DrawUtil falls back if EITHER dimension is one, even the cross axis.
	if (Rect.size.width == 1 || Rect.size.height == 1)
		return DrawTheme(Context, Rect, Theme::SolidStyle(MidpointColor(Style.Color1, Style.Color2)));
	int begin = 0, end = 0;
	if (!GetVisibleStripes(Context, Rect, Horizontal, begin, end))
		return false;
	if (begin == end)
		return true;
	const int extent = static_cast<int>(Horizontal ? Rect.size.width : Rect.size.height);
	const CGFloat origin = Horizontal ? Rect.origin.x : Rect.origin.y;
	ColorSpacePtr colorSpace(CGColorSpaceCreateWithName(kCGColorSpaceSRGB), CGColorSpaceRelease);
	if (!colorSpace)
		return false;
	GraphicsState state(Context);
	CGContextClipToRect(Context, Rect);
	CGContextSetShouldAntialias(Context, false);
	CGContextSetFillColorSpace(Context, colorSpace.get());
	for (int pos = begin; pos < end; ++pos) {
		// Equivalent to DrawUtil's absolute-coordinate formula, using relative
		// int64 arithmetic to avoid overflow and preserve the original stripe phase.
		const std::int64_t distance = Mirrored ? std::abs(std::int64_t(extent - 1) - 2 * std::int64_t(pos))
			: extent - 1 - pos;
		const auto ratio = static_cast<std::uint8_t>(distance * 255 / (extent - 1));
		auto color = Theme::MixColor(Style.Color1, Style.Color2, ratio);
		if (pos % 2 == 1)
			color = Theme::MixColor(Theme::ThemeColor(0, 0, 0), color, 48);
		// Theme.cpp uses default black/48 lines and the COLORREF path ignores alpha.
		const CGFloat components[] = {color.Red / 255.0, color.Green / 255.0, color.Blue / 255.0, 1};
		CGContextSetFillColor(Context, components);
		CGContextFillRect(Context, Horizontal ? CGRectMake(origin + pos, Rect.origin.y, 1, Rect.size.height)
			: CGRectMake(Rect.origin.x, origin + pos, Rect.size.width, 1));
	}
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

bool NormalizeSingleLineText(std::u16string_view &Text)
{
	const auto end = Text.find(u'\0');
	if (end != std::u16string_view::npos)
		Text = Text.substr(0, end);
	if (Text.size() > static_cast<std::size_t>((std::numeric_limits<CFIndex>::max)()))
		return false;
	for (std::size_t i = 0; i < Text.size(); ++i) {
		const auto ch = Text[i];
		if (ch < 0x20 || (ch >= 0x7f && ch <= 0x9f) || ch == 0x2028 || ch == 0x2029)
			return false;
		if (ch >= 0xd800 && ch <= 0xdbff) {
			if (++i == Text.size() || Text[i] < 0xdc00 || Text[i] > 0xdfff)
				return false;
		} else if (ch >= 0xdc00 && ch <= 0xdfff) {
			return false;
		}
	}
	return true;
}

CTLineRef CreateTextLine(CTFontRef Font, std::u16string_view Text, CGColorRef Color = nullptr)
{
	const void *keys[] = {kCTFontAttributeName, kCTForegroundColorAttributeName};
	const void *values[] = {Font, Color};
	CFPtr<CFDictionaryRef> attributes(CFDictionaryCreate(kCFAllocatorDefault, keys, values, Color ? 2 : 1,
		&kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks), CFRelease);
	if (!attributes)
		return nullptr;
	CFPtr<CFStringRef> string(CFStringCreateWithCharacters(kCFAllocatorDefault,
		reinterpret_cast<const UniChar *>(Text.data()), static_cast<CFIndex>(Text.size())), CFRelease);
	if (!string)
		return nullptr;
	CFPtr<CFAttributedStringRef> attributed(CFAttributedStringCreate(kCFAllocatorDefault,
		string.get(), attributes.get()), CFRelease);
	return attributed ? CTLineCreateWithAttributedString(attributed.get()) : nullptr;
}

bool GetLineMetrics(CTLineRef Line, ThemeTextMetrics *Metrics)
{
	ThemeTextMetrics result;
	result.Width = CTLineGetTypographicBounds(Line, &result.Ascent, &result.Descent, &result.Leading);
	if (!std::isfinite(result.Width) || !std::isfinite(result.Ascent)
			|| !std::isfinite(result.Descent) || !std::isfinite(result.Leading))
		return false;
	*Metrics = result;
	return true;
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
	if (Context == nullptr || !ValidRect(Rect) || !SupportedGradient(Style)
			|| (NeedsStripes(Style) && !ValidStripeRect(Rect)))
		return false;
	const bool horizontal = Style.Direction == Direction::Horz || Style.Direction == Direction::HorzMirror;
	const bool mirrored = Style.Direction == Direction::HorzMirror || Style.Direction == Direction::VertMirror;
	if (Style.Type == Theme::GradientType::Interlaced)
		return DrawInterlaced(Context, Rect, Style, horizontal, mirrored);
	const bool glossy = Style.Type == Theme::GradientType::Glossy;
	if (!glossy && !mirrored)
		return DrawAlphaNormal(Context, Rect, Style.Color1, Style.Color2, horizontal);
	if (!glossy && !NeedsStripes(Style) && (horizontal ? Rect.size.width : Rect.size.height) == 1)
		return DrawTheme(Context, Rect, Theme::SolidStyle(MidpointColor(Style.Color1, Style.Color2)));

	// DrawUtil divides mirror and glossy gradients at an integer coordinate. The pixel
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
	if (glossy) {
		// FillGlossyGradient uses the same integer split even for non-mirrored
		// directions. Unlike Normal, its one-pixel case is handled by the
		// nonempty half; do not replace the entire style with a midpoint fill.
		if (first.size.width < 0 || first.size.height < 0 || second.size.width < 0 || second.size.height < 0)
			return false;
		const auto center = mirrored ? Style.Color2 : MidpointColor(Style.Color1, Style.Color2);
		const auto end = mirrored ? Style.Color1 : Style.Color2;
		const Theme::ThemeColor white(255, 255, 255);
		// Theme.cpp calls DrawUtil's default gloss ratios (96 and 48).
		// That COLORREF path ignores both input alphas.
		return (!ValidRect(first) || DrawNormal(Context, first,
			Theme::MixColor(white, Style.Color1, 96), Theme::MixColor(white, center, 48), horizontal))
			&& (!ValidRect(second) || DrawNormal(Context, second, center, end, horizontal));
	}
	if (NeedsStripes(Style)) {
		// The RGBA mirror path skips empty halves before blending. A one-pixel
		// mirrored rectangle can therefore use reversed colors and alphas.
		return (!ValidRect(first) || DrawAlphaNormal(Context, first, Style.Color1, Style.Color2, horizontal))
			&& (!ValidRect(second) || DrawAlphaNormal(Context, second, Style.Color2, Style.Color1, horizontal));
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

bool DrawThemeBorderPixels(CGContextRef Context, CGRect *PixelRect, CGFloat BackingScale,
	const Theme::BorderStyle &Style, int DPI)
{
	using Type = Theme::BorderType;
	if (!PixelRect || !ValidPixelContext(Context, *PixelRect, BackingScale))
		return false;
	if (Style.Type == Type::None)
		return true;
	if (Style.Type != Type::Solid && Style.Type != Type::Sunken && Style.Type != Type::Raised)
		return false;
	const auto left = TVTest::Style::ToPhysicalPixels(Style.Width.Left, DPI);
	const auto top = TVTest::Style::ToPhysicalPixels(Style.Width.Top, DPI);
	const auto right = TVTest::Style::ToPhysicalPixels(Style.Width.Right, DPI);
	const auto bottom = TVTest::Style::ToPhysicalPixels(Style.Width.Bottom, DPI);
	if (!left || !top || !right || !bottom || *left < 0 || *top < 0 || *right < 0 || *bottom < 0)
		return false;
	if (*left == 0 && *top == 0 && *right == 0 && *bottom == 0)
		return true;
	const auto outer = *PixelRect;
	auto color1 = Style.Color, color2 = Style.Color;
	if (Style.Type == Type::Sunken) {
		color1 = Theme::GetShadowColor(Style.Color);
		color2 = Theme::GetHighlightColor(Style.Color);
	} else if (Style.Type == Type::Raised) {
		color1 = Theme::GetHighlightColor(Style.Color);
		color2 = Theme::GetShadowColor(Style.Color);
	}
	ColorSpacePtr colorSpace(CGColorSpaceCreateWithName(kCGColorSpaceSRGB), CGColorSpaceRelease);
	if (!colorSpace)
		return false;
	GraphicsState state(Context);
	CGContextScaleCTM(Context, 1 / BackingScale, 1 / BackingScale);
	CGContextClipToRect(Context, outer);
	CGContextSetFillColorSpace(Context, colorSpace.get());
	// Follow Theme.cpp's FillBorder clipping and top/bottom/left/right order.
	const auto fill = [&](CGRect area, CGRect stripe, const Theme::ThemeColor &color) {
		if (area.size.width <= 0 || area.size.height <= 0)
			return;
		const auto clipped = CGRectIntersection(area, stripe);
		if (CGRectIsNull(clipped) || CGRectIsEmpty(clipped))
			return;
		const CGFloat components[] = {color.Red / 255.0, color.Green / 255.0, color.Blue / 255.0, 1};
		CGContextSetFillColor(Context, components);
		CGContextFillRect(Context, clipped);
	};
	auto area = outer;
	if (*top > 0) {
		fill(area, CGRectMake(area.origin.x, area.origin.y, area.size.width, *top), color1);
		area.origin.y += *top;
		area.size.height -= *top;
	}
	if (*bottom > 0) {
		fill(area, CGRectMake(area.origin.x, area.origin.y + area.size.height - *bottom,
			area.size.width, *bottom), color2);
		area.size.height -= *bottom;
	}
	if (*left > 0) {
		fill(area, CGRectMake(area.origin.x, area.origin.y, *left, area.size.height), color1);
		area.origin.x += *left;
		area.size.width -= *left;
	}
	if (*right > 0)
		fill(area, CGRectMake(area.origin.x + area.size.width - *right, area.origin.y, *right, area.size.height), color2);
	// The original 1px GDI polyline fast path assigns one corner differently
	// from its wider-border fill path. Preserve that ownership on the pixel grid.
	if (*left == 1 && *top == 1 && *right == 1 && *bottom == 1) {
		if (Style.Type == Type::Sunken)
			fill(outer, CGRectMake(outer.origin.x, CGRectGetMaxY(outer) - 1, 1, 1), color1);
		else if (Style.Type == Type::Raised)
			fill(outer, CGRectMake(CGRectGetMaxX(outer) - 1, outer.origin.y, 1, 1), color2);
	}
	*PixelRect = CGRectMake(outer.origin.x + *left, outer.origin.y + *top,
		outer.size.width - *left - *right, outer.size.height - *top - *bottom);
	return true;
}

bool DrawThemePixels(CGContextRef Context, CGRect PixelRect, CGFloat BackingScale, const Theme::FillStyle &Style)
{
	if (!ValidPixelContext(Context, PixelRect, BackingScale) || !SupportedFill(Style)
			|| !SupportedFillRect(PixelRect, Style))
		return false;
	switch (Style.Type) {
	case Theme::FillType::None:
		return true;
	case Theme::FillType::Solid:
		return DrawThemePixels(Context, PixelRect, BackingScale, Style.Solid);
	case Theme::FillType::Gradient:
		return DrawThemePixels(Context, PixelRect, BackingScale, Style.Gradient);
	}
	return false;
}

bool DrawThemeBackgroundPixels(CGContextRef Context, CGRect *PixelRect, CGFloat BackingScale,
	const Theme::BackgroundStyle &Style, int DPI)
{
	if (!PixelRect || !ValidPixelContext(Context, *PixelRect, BackingScale) || !SupportedFill(Style.Fill)
			|| !SupportedFillRect(*PixelRect, Style.Fill))
		return false;
	// Match CThemeDraw's border-then-interior sequence. Validate fill support
	// first so an unsupported fill cannot leave a border-only partial result.
	auto interior = *PixelRect;
	if (!DrawThemeBorderPixels(Context, &interior, BackingScale, Style.Border, DPI))
		return false;
	if (Style.Fill.Type != Theme::FillType::None && interior.size.width > 0 && interior.size.height > 0) {
		if (!DrawThemePixels(Context, interior, BackingScale, Style.Fill))
			return false;
	}
	*PixelRect = interior;
	return true;
}

bool MeasureThemeTextPixels(CTFontRef Font, std::u16string_view Text, ThemeTextMetrics *Metrics)
{
	if (!Font || !Metrics || !NormalizeSingleLineText(Text))
		return false;
	if (Text.empty()) {
		*Metrics = {};
		return true;
	}
	CFPtr<CTLineRef> line(CreateTextLine(Font, Text), CFRelease);
	return line && GetLineMetrics(line.get(), Metrics);
}

bool DrawThemeTextPixels(CGContextRef Context, CGRect PixelRect, CGFloat BackingScale,
	const Theme::ForegroundStyle &Style, CTFontRef Font, std::u16string_view Text,
	ThemeTextOptions Options)
{
	if (!ValidPixelContext(Context, PixelRect, BackingScale))
		return false;
	// Like Theme::Draw(Foreground), None succeeds without using text or font.
	if (Style.Fill.Type == Theme::FillType::None)
		return true;
	if ((Style.Fill.Type != Theme::FillType::Solid && Style.Fill.Type != Theme::FillType::Gradient) || !Font)
		return false;
	if (!NormalizeSingleLineText(Text))
		return false;
	if (Text.empty())
		return true;
	const auto color = Style.Fill.GetSolidColor();
	ColorSpacePtr space(CGColorSpaceCreateWithName(kCGColorSpaceSRGB), CGColorSpaceRelease);
	if (!space)
		return false;
	const CGFloat components[] = {color.Red / 255.0, color.Green / 255.0, color.Blue / 255.0, 1};
	CFPtr<CGColorRef> foreground(CGColorCreate(space.get(), components), CFRelease);
	if (!foreground)
		return false;
	CFPtr<CTLineRef> line(CreateTextLine(Font, Text, foreground.get()), CFRelease);
	if (!line)
		return false;
	if (Options.EndEllipsis && CTLineGetTypographicBounds(line.get(), nullptr, nullptr, nullptr) > PixelRect.size.width) {
		// Native GDI reference cases retain at least the first character plus
		// three periods, even when that minimum must be clipped. Keep a whole
		// composed cluster here so UTF-16/combining sequences are not split.
		CFPtr<CFStringRef> source(CFStringCreateWithCharacters(kCFAllocatorDefault,
			reinterpret_cast<const UniChar *>(Text.data()), static_cast<CFIndex>(Text.size())), CFRelease);
		if (!source)
			return false;
		const auto first = CFStringGetRangeOfComposedCharactersAtIndex(source.get(), 0);
		if (first.location != 0 || first.length <= 0 || static_cast<std::size_t>(first.length) > Text.size())
			return false;
		std::u16string minimum(Text.substr(0, static_cast<std::size_t>(first.length)));
		minimum += u"...";
		CFPtr<CTLineRef> minimumLine(CreateTextLine(Font, minimum, foreground.get()), CFRelease);
		if (!minimumLine)
			return false;
		if (CTLineGetTypographicBounds(minimumLine.get(), nullptr, nullptr, nullptr) > PixelRect.size.width) {
			line = std::move(minimumLine);
		} else {
			CFPtr<CTLineRef> token(CreateTextLine(Font, u"...", foreground.get()), CFRelease);
			if (!token)
				return false;
			CFPtr<CTLineRef> truncated(CTLineCreateTruncatedLine(line.get(), PixelRect.size.width,
				kCTLineTruncationEnd, token.get()), CFRelease);
			if (!truncated)
				return false;
			line = std::move(truncated);
		}
	}
	ThemeTextMetrics metrics;
	if (!GetLineMetrics(line.get(), &metrics))
		return false;
	const auto x = PixelRect.origin.x + (Options.HorizontalCenter ? (PixelRect.size.width - metrics.Width) / 2 : 0);
	const auto y = PixelRect.origin.y + (PixelRect.size.height - metrics.Ascent - metrics.Descent) / 2 + metrics.Ascent;
	if (!std::isfinite(x) || !std::isfinite(y))
		return false;
	// Text matrix/position are not covered by SaveGState. Preserve them too.
	const auto matrix = CGContextGetTextMatrix(Context);
	const auto position = CGContextGetTextPosition(Context);
	{
		GraphicsState state(Context);
		CGContextScaleCTM(Context, 1 / BackingScale, 1 / BackingScale);
		CGContextClipToRect(Context, PixelRect);
		CGContextSetTextMatrix(Context, CGAffineTransformMakeScale(1, -1));
		CGContextSetTextDrawingMode(Context, kCGTextFill);
		CGContextSetTextPosition(Context, x, y);
		CTLineDraw(line.get(), Context);
	}
	CGContextSetTextMatrix(Context, matrix);
	CGContextSetTextPosition(Context, position.x, position.y);
	return true;
}

}
