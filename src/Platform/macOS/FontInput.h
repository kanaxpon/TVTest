// SPDX-License-Identifier: GPL-2.0-or-later
#ifndef TVTEST_MACOS_FONT_INPUT_H
#define TVTEST_MACOS_FONT_INPUT_H
#include "IniInput.h"
#include "../../IniParsing.h"
#include "../../FontSettingsParsing.h"
#include "../../FontSize.h"
#include "../../SettingsInteger.h"

namespace TVTest::MacOS
{
// Read a single original comma-separated Font setting. This is the field
// input boundary, not LOGFONT conversion, legacy Name/Size fallback or
// .PointSize resolution. First section/key and quoting follow CSettings.
// Match its 64-TCHAR buffer: at most 63 UTF-16 code units reach the parser.
// Missing/invalid face or I/O failure calls no setters; other empty fields
// are skipped. Callback views borrow temporary input and must be copied.
// Exceptions propagate without rollback. Do not call synchronous I/O on GUI.
template<typename Setter>
bool ReadFontSettingFields(const std::filesystem::path &Path, std::u16string_view Section,
	std::u16string_view Name, Setter &&Set, std::error_code &Error,
	IniEncoding Encoding = IniEncoding::Windows932)
{
	std::u16string text;
	if (!LoadIniText(Path, &text, Error, Encoding))
		return false;
	const auto value = Ini::FindFirstValue(std::u16string_view(text), Section, Name);
	if (!value || !SettingsParsing::ReadFontFields(value->substr(0, 63), Set)) {
		Error = std::make_error_code(std::errc::invalid_argument);
		return false;
	}
	return true;
}
// Resolve only the size component: a nonempty .PointSize wins, including
// zero/invalid-to-zero. Missing/empty falls back to the supplied LOGFONT height.
// Does not read legacy Name/Size keys or construct/select a CTFont. Success
// updates Size and optional ExplicitPointSize; all failures preserve both.
inline bool ReadFontSizeSetting(const std::filesystem::path &Path, std::u16string_view Section,
	std::u16string_view Name, int LogHeight, int DPI, Style::IntValue *Size,
	bool *ExplicitPointSize, std::error_code &Error, IniEncoding Encoding = IniEncoding::Windows932)
{
	if (!Size) {
		Error = std::make_error_code(std::errc::invalid_argument);
		return false;
	}
	std::u16string text;
	if (!LoadIniText(Path, &text, Error, Encoding))
		return false;
	std::u16string key(Name);
	key += u".PointSize";
	const auto value = Ini::FindFirstValue(std::u16string_view(text), Section, std::u16string_view(key));
	const auto point = value ? SettingsParsing::ParseInteger(*value) : std::optional<int>();
	Style::IntValue result;
	if (point) {
		result = Style::MakeFontPointSize(*point);
	} else {
		const auto fallback = Style::FontSizeFromLogHeight(LogHeight, DPI);
		if (!fallback) {
			Error = std::make_error_code(DPI < 1 ? std::errc::invalid_argument : std::errc::result_out_of_range);
			return false;
		}
		result = *fallback;
	}
	*Size = result;
	if (ExplicitPointSize)
		*ExplicitPointSize = point.has_value();
	return true;
}

}
#endif
