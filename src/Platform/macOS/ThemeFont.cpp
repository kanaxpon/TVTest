// SPDX-License-Identifier: GPL-2.0-or-later
#include "ThemeFont.h"
#include "../../StyleScaling.h"
#include <cmath>
#include <limits>
#include <memory>
#include <type_traits>
namespace TVTest::MacOS
{
namespace {
template<typename T>
using CFPtr = std::unique_ptr<std::remove_pointer_t<T>, decltype(&CFRelease)>;
}
CTFontRef CreateThemeFont(std::u16string_view Family, CGFloat PixelSize, int Weight,
	bool Italic, std::error_code &Error)
{
	Error = std::make_error_code(std::errc::invalid_argument);
	if (Family.empty() || Family.size() > static_cast<std::size_t>((std::numeric_limits<CFIndex>::max)())
		|| !std::isfinite(PixelSize) || PixelSize <= 0 || PixelSize > (std::numeric_limits<int>::max)())
		return nullptr;
	for (std::size_t i = 0; i < Family.size(); ++i) {
		const auto ch = Family[i];
		if (ch == 0) return nullptr;
		if (ch >= 0xd800 && ch <= 0xdbff) {
			if (++i == Family.size() || Family[i] < 0xdc00 || Family[i] > 0xdfff) return nullptr;
		} else if (ch >= 0xdc00 && ch <= 0xdfff) return nullptr;
	}
	Error = std::make_error_code(std::errc::not_supported);
	if (Weight != 0 && Weight != 400 && Weight != 700)
		return nullptr;
	CFPtr<CFStringRef> name(CFStringCreateWithCharacters(kCFAllocatorDefault,
		reinterpret_cast<const UniChar *>(Family.data()), static_cast<CFIndex>(Family.size())), CFRelease);
	if (!name) { Error = std::make_error_code(std::errc::not_enough_memory); return nullptr; }
	CFPtr<CTFontRef> base(CTFontCreateWithName(name.get(), PixelSize, nullptr), CFRelease);
	if (!base) return nullptr;
	const CTFontSymbolicTraits mask = kCTFontBoldTrait | kCTFontItalicTrait;
	const CTFontSymbolicTraits traits = (Weight == 700 ? kCTFontBoldTrait : Weight == 0 ? (CTFontGetSymbolicTraits(base.get()) & kCTFontBoldTrait) : 0) | (Italic ? kCTFontItalicTrait : 0);
	CFPtr<CTFontRef> result(CTFontCreateCopyWithSymbolicTraits(base.get(), PixelSize, nullptr, traits, mask), CFRelease);
	if (!result || (CTFontGetSymbolicTraits(result.get()) & mask) != traits)
		return nullptr;
	CFPtr<CFStringRef> actual(CTFontCopyFamilyName(result.get()), CFRelease);
	if (!actual || CFStringCompare(name.get(), actual.get(), kCFCompareCaseInsensitive) != kCFCompareEqualTo)
		return nullptr;
	Error.clear();
	return result.release();
}
CTFontRef CreateThemeFont(const Style::Font &Font, int DPI, std::error_code &Error, bool ScaleFont)
{
	Error = std::make_error_code(std::errc::invalid_argument);
	if (DPI < 1) return nullptr;
	const auto &lf = Font.LogFont;
	std::int64_t height = lf.lfHeight;
	if (ScaleFont && Font.Size.Unit != Style::UnitType::Undefined) {
		const auto pixels = Style::ToPhysicalPixels(Font.Size, DPI);
		if (!pixels) { Error = std::make_error_code(std::errc::result_out_of_range); return nullptr; }
		// RealizeFontSize preserves the original height when scaling gives zero.
		if (*pixels != 0) height = height >= 0 ? static_cast<std::int64_t>(*pixels) : -static_cast<std::int64_t>(*pixels);
	}
	if (height < (std::numeric_limits<int>::min)() || height > (std::numeric_limits<int>::max)()) {
		Error = std::make_error_code(std::errc::result_out_of_range);
		return nullptr;
	}
	Error = std::make_error_code(std::errc::not_supported);
	if (height >= 0 || lf.lfWidth != 0 || lf.lfEscapement != 0 || lf.lfOrientation != 0
		|| lf.lfUnderline != 0 || lf.lfStrikeOut != 0 || lf.lfCharSet > 1
		|| lf.lfOutPrecision != 0 || lf.lfClipPrecision != 0 || lf.lfQuality > 1 || lf.lfPitchAndFamily != 0)
		return nullptr;
	if (-height > (std::numeric_limits<int>::max)()) {
		Error = std::make_error_code(std::errc::result_out_of_range);
		return nullptr;
	}
	const auto end = std::find(std::begin(lf.lfFaceName), std::end(lf.lfFaceName), char16_t(0));
	if (end == std::end(lf.lfFaceName)) {
		Error = std::make_error_code(std::errc::invalid_argument);
		return nullptr;
	}
	return CreateThemeFont(std::u16string_view(lf.lfFaceName, static_cast<std::size_t>(end - lf.lfFaceName)),
		static_cast<CGFloat>(-height), lf.lfWeight, lf.lfItalic != 0, Error);
}

}
