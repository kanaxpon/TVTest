// SPDX-License-Identifier: GPL-2.0-or-later
#ifndef TVTEST_MACOS_INI_INPUT_H
#define TVTEST_MACOS_INI_INPUT_H

#include <filesystem>
#include <string>
#include <system_error>

namespace TVTest::MacOS
{
// macOS has no CP_ACP. Default to Japanese Windows (932); do not guess UTF-8.
enum class IniEncoding { Windows932, UTF8 };
// Read-only, synchronous regular-file input. Call outside GUI work. UTF-16LE
// BOM overrides Encoding. The original 1MiB limit and <=2-byte empty-file
// rule are preserved. Output changes only on success; Error clears on success.
bool LoadIniText(const std::filesystem::path &Path, std::u16string *Text,
	std::error_code &Error, IniEncoding Encoding = IniEncoding::Windows932);
}

#endif
