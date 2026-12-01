// SPDX-License-Identifier: GPL-2.0-or-later
#ifndef TVTEST_MACOS_THEME_INPUT_H
#define TVTEST_MACOS_THEME_INPUT_H

#include "IniInput.h"
#include "../../SettingsParsing.h"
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
}
#endif
