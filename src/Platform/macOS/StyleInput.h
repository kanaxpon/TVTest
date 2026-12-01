// SPDX-License-Identifier: GPL-2.0-or-later
#ifndef TVTEST_MACOS_STYLE_INPUT_H
#define TVTEST_MACOS_STYLE_INPUT_H

#include "IniInput.h"
#include "../../StyleEntries.h"
#include "../../SettingsParsing.h"

namespace TVTest::MacOS
{
// Read and emit [Styles] values through the original typed-Set boundary.
// ReadStyleConfiguration also emits [Settings]; neither API saves/applies GUI state. Set must copy
// retained data. I/O/decode failure calls no setters; invalid tokens skip.
// Setter return values are ignored, as in Load; exceptions propagate without
// rolling back earlier setter calls. A successful read may emit no entries.
template<typename Setter>
bool ReadStyleEntries(const std::filesystem::path &Path, Setter &&Set,
	std::error_code &Error, IniEncoding Encoding = IniEncoding::Windows932)
{
	std::u16string text;
	if (!LoadIniText(Path, &text, Error, Encoding))
		return false;
	Style::VisitEntries(std::u16string_view(text), Set);
	return true;
}
// Emit known Settings fields in the original Load order. Missing/invalid
// fields preserve caller defaults. First section/key and fixed buffer sizes
// follow CSettings. Malformed/out-of-int-range DPI is rejected on macOS.
template<typename Setter>
void ApplyStyleSettings(std::u16string_view Text, Setter &&Set)
{
	const auto get = [&](std::u16string_view name) {
		return Ini::FindFirstValue(Text, std::u16string_view(u"Settings"), name);
	};
	if (const auto text = get(u"DPI")) {
		const auto value = Style::ParseIntValue(Ini::TrimName(text->substr(0, 15)));
		if (value && value->Unit == Style::UnitType::LogicalPixel && value->Value > 0)
			Set(std::u16string_view(u"DPI"), value->Value);
	}
	for (const auto name : {u"HandleDPIChanged", u"ScaleFont", u"UseDarkMenu", u"DarkDialog"}) {
		if (const auto text = get(name)) {
			if (const auto value = SettingsParsing::ParseBool(text->substr(0, 7)))
				Set(std::u16string_view(name), *value);
		}
	}
}

// Load once, then Settings before Styles. Same setter/exception contract as
// ReadStyleEntries; this emits configuration data, not GUI operations.
template<typename OptionsSetter, typename EntriesSetter>
bool ReadStyleConfiguration(const std::filesystem::path &Path, OptionsSetter &&SetOptions,
	EntriesSetter &&SetEntry, std::error_code &Error, IniEncoding Encoding = IniEncoding::Windows932)
{
	std::u16string text;
	if (!LoadIniText(Path, &text, Error, Encoding))
		return false;
	ApplyStyleSettings(std::u16string_view(text), SetOptions);
	Style::VisitEntries(std::u16string_view(text), SetEntry);
	return true;
}

}

#endif
