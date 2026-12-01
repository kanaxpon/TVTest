// SPDX-License-Identifier: GPL-2.0-or-later
#ifndef TVTEST_MACOS_STYLE_INPUT_H
#define TVTEST_MACOS_STYLE_INPUT_H

#include "IniInput.h"
#include "../../StyleEntries.h"

namespace TVTest::MacOS
{
// Read and emit [Styles] values through the original typed-Set boundary.
// Does not load [Settings] DPI/flags or save/apply GUI state. Set must copy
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
}

#endif
