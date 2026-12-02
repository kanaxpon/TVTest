// SPDX-License-Identifier: GPL-2.0-or-later
#ifndef TVTEST_MACOS_THEME_INPUT_H
#define TVTEST_MACOS_THEME_INPUT_H

#include "IniInput.h"
#include "../../SettingsParsing.h"
#include "../../ThemeParsing.h"
#include "../../ColorSchemeSettings.h"
#include "../../ColorSchemeLoad.h"
#include "../../ColorSchemeFile.h"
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


namespace Detail
{
inline bool ApplyColorSchemeHeader(std::u16string_view Text, std::u16string &Name, bool &Light, std::error_code &Error)
{
	const auto section = std::u16string_view(u"ColorScheme");
	if (!Ini::VisitSectionEntries(Text, section, [](auto, auto) {})) {
		Error = std::make_error_code(std::errc::invalid_argument);
		return false;
	}
	std::optional<std::u16string> name;
	if (const auto value = Ini::FindFirstValue(Text, section, std::u16string_view(u"Name")))
		name = std::u16string(value->substr(0, 127));
	std::optional<bool> light;
	if (const auto value = Ini::FindFirstValue(Text, section, std::u16string_view(u"Base")))
		light = ColorSchemeData::ParseLightBase(value->substr(0, 7));
	if (name)
		Name.swap(*name);
	if (light)
		Light = *light;
	return true;
}
}

// Header fields only; retains existing names and has no filename fallback.
inline bool ReadColorSchemeHeader(const std::filesystem::path &Path,
	std::u16string &Name, bool &Light, std::error_code &Error,
	IniEncoding Encoding = IniEncoding::Windows932)
{
	std::u16string text;
	if (!LoadIniText(Path, &text, Error, Encoding))
		return false;
	return Detail::ApplyColorSchemeHeader(std::u16string_view(text), Name, Light, Error);
}

// One file read, then the same Name/Base and full value pipeline as Windows.
// State borrows initialized original arrays; Load does not call SetDefault.
// I/O/decode/missing-section failure leaves all outputs unchanged. Exceptions
// propagate and may leave partial updates, as CColorScheme::Load does.
// This does not apply GUI state, record a file path, save, or infer a file name.
// Use off the GUI thread. Resolve drawing styles from the final color array.
template<typename Fill>
bool ReadColorScheme(const std::filesystem::path &Path,
	ColorSchemeData::StateView<Theme::ThemeColor, Fill> State,
	std::u16string &Name, bool &Light, std::error_code &Error,
	IniEncoding Encoding = IniEncoding::Windows932)
{
	std::u16string text;
	if (!LoadIniText(Path, &text, Error, Encoding))
		return false;
	if (!Detail::ApplyColorSchemeHeader(std::u16string_view(text), Name, Light, Error))
		return false;
	const auto get = [&](std::wstring_view Section, const std::wstring &Key) {
		// All metadata keys and reserved section names are ASCII.
		const std::u16string section(Section.begin(), Section.end()), key(Key.begin(), Key.end());
		return Ini::FindFirstValue(std::u16string_view(text), std::u16string_view(section), std::u16string_view(key));
	};
	ColorSchemeData::LoadValues(State, Light, get, ColorSchemeData::ToThemeColor,
		[](Theme::ThemeColor A, Theme::ThemeColor B) { return Theme::MixColor(A, B); });
	return true;
}


// Path-overload boundary from CColorScheme::Load(path). Keep the supplied
// native path exactly (no canonicalization). Only an empty final Name uses
// the basename fallback, including explicit Name="". A retained nonempty name
// wins. Value-read failure leaves path and all other outputs unchanged.
// Native path-to-UTF16 conversion/allocation exceptions propagate with possible
// partial updates, as with the existing load API. No GUI application or saving.
template<typename Fill>
bool ReadColorSchemeFile(const std::filesystem::path &Path,
	ColorSchemeData::StateView<Theme::ThemeColor, Fill> State,
	std::u16string &Name, bool &Light, std::filesystem::path &LoadedPath,
	std::error_code &Error, IniEncoding Encoding = IniEncoding::Windows932)
{
	if (!ReadColorScheme(Path, State, Name, Light, Error, Encoding))
		return false;
	LoadedPath = Path;
	if (Name.empty()) {
		const auto fileName = Path.filename().u16string();
		Name = ColorSchemeData::FileNameFallback(std::u16string_view(fileName));
	}
	return true;
}

}
#endif
