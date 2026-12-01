// SPDX-License-Identifier: GPL-2.0-or-later
#ifndef TVTEST_MACOS_THEME_INPUT_H
#define TVTEST_MACOS_THEME_INPUT_H

#include "IniInput.h"
#include "../../SettingsParsing.h"
#include "../../ThemeParsing.h"
#include "../../ColorSchemeSettings.h"
#include <span>

namespace TVTest::MacOS
{
// Read only requested ColorScheme colors, in caller-provided key order.
// This does not construct CColorScheme or implement its defaults/fallback maps.
// First section/key, exact outer quotes and the 7-character color buffer
// follow CSettings. Missing/invalid entries leave caller defaults unchanged.
// Names and callback arguments are borrowed; copy retained data. Setter return
// values are ignored, exceptions propagate without rollback. I/O/decode failure
// calls no setters; a successful file read can emit zero colors. Use off the GUI thread.
template<typename Setter>
bool ReadColorSchemeColors(const std::filesystem::path &Path,
	std::span<const std::u16string_view> Names, Setter &&Set, std::error_code &Error,
	IniEncoding Encoding = IniEncoding::Windows932)
{
	std::u16string text;
	if (!LoadIniText(Path, &text, Error, Encoding))
		return false;
	for (const auto name : Names) {
		if (const auto value = Ini::FindFirstValue(std::u16string_view(text), std::u16string_view(u"ColorScheme"), name)) {
			if (const auto color = SettingsParsing::ParseColor(value->substr(0, 7)))
				Set(name, *color);
		}
	}
	return true;
}

// Exact existing keys; e.g. StatusBackStyle, StatusBackGradient,
// StatusBackGradientDirection and StatusBorder. No Style/Type aliasing.
struct ColorSchemeStyleKeys
{
	std::span<const std::u16string_view> FillTypes;
	std::span<const std::u16string_view> GradientTypes;
	std::span<const std::u16string_view> GradientDirections;
	std::span<const std::u16string_view> BorderTypes;
};

// Emit only valid explicit values, grouped in the above order. The original
// CColorScheme defaults, loaded flags and absence-dependent inheritance are
// not applied here. A full loader must retain missing vs invalid distinctions
// using FindFirstValue, rather than infer presence from emitted values.
// Same ownership/error/exception contract as ReadColorSchemeColors.
template<typename Setter>
bool ReadColorSchemeStyles(const std::filesystem::path &Path,
	const ColorSchemeStyleKeys &Keys, Setter &&Set, std::error_code &Error,
	IniEncoding Encoding = IniEncoding::Windows932)
{
	std::u16string text;
	if (!LoadIniText(Path, &text, Error, Encoding))
		return false;
	const auto emit = [&](std::u16string_view section, std::span<const std::u16string_view> names, auto parse) {
		for (const auto name : names) {
			if (const auto value = Ini::FindFirstValue(std::u16string_view(text), section, name)) {
				// CColorScheme::Load uses TCHAR[MAX_COLORSCHEME_NAME = 128].
				if (const auto style = parse(value->substr(0, 127)))
					Set(name, *style);
			}
		}
	};
	emit(u"ColorScheme", Keys.FillTypes, [](auto value) { return Theme::ParseFillType(value); });
	emit(u"ColorScheme", Keys.GradientTypes, [](auto value) { return Theme::ParseGradientType(value); });
	emit(u"ColorScheme", Keys.GradientDirections, [](auto value) { return Theme::ParseGradientDirection(value); });
	emit(u"Style", Keys.BorderTypes, [](auto value) { return Theme::ParseBorderType(value); });
	return true;
}


// Resolve all original fill settings, including defaults and absence-only
// inheritance. Missing ColorScheme is an error, before outputs are modified.
// This is not a full theme loader: color/border/base/name phases remain separate.
// Synchronous I/O must be off the GUI thread; exceptions propagate without rollback.
template<typename Fill>
bool ReadColorSchemeFillSettings(const std::filesystem::path &Path,
	std::span<Fill, ColorSchemeData::NUM_GRADIENTS> Fills, std::error_code &Error,
	IniEncoding Encoding = IniEncoding::Windows932)
{
	std::u16string text;
	if (!LoadIniText(Path, &text, Error, Encoding))
		return false;
	const auto section = std::u16string_view(u"ColorScheme");
	if (!Ini::VisitSectionEntries(std::u16string_view(text), section, [](auto, auto) {})) {
		Error = std::make_error_code(std::errc::invalid_argument);
		return false;
	}
	ColorSchemeData::LoadFillSettings(Fills, [&](const std::wstring &Name) {
		// Shared metadata keys/suffixes are ASCII, unlike their display labels.
		const std::u16string key(Name.begin(), Name.end());
		return Ini::FindFirstValue(std::u16string_view(text), section, std::u16string_view(key));
	});
	return true;
}


// Header fields from CColorScheme::Load(CSettings&). Missing fields preserve
// outputs, an explicit empty Name clears it. No filename-based name fallback,
// path state, GUI application or saving. Missing section/I/O/decode leaves both
// outputs unchanged. Parse first, then commit; allocation exceptions propagate.
inline bool ReadColorSchemeHeader(const std::filesystem::path &Path,
	std::u16string &Name, bool &Light, std::error_code &Error,
	IniEncoding Encoding = IniEncoding::Windows932)
{
	std::u16string text;
	if (!LoadIniText(Path, &text, Error, Encoding))
		return false;
	const auto section = std::u16string_view(u"ColorScheme");
	if (!Ini::VisitSectionEntries(std::u16string_view(text), section, [](auto, auto) {})) {
		Error = std::make_error_code(std::errc::invalid_argument);
		return false;
	}
	std::optional<std::u16string> name;
	if (const auto value = Ini::FindFirstValue(std::u16string_view(text), section, std::u16string_view(u"Name")))
		name = std::u16string(value->substr(0, 127));
	std::optional<bool> light;
	if (const auto value = Ini::FindFirstValue(std::u16string_view(text), section, std::u16string_view(u"Base")))
		light = ColorSchemeData::ParseLightBase(value->substr(0, 7));
	if (name)
		Name.swap(*name);
	if (light)
		Light = *light;
	return true;
}

}
#endif
