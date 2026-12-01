// SPDX-License-Identifier: GPL-2.0-or-later
// Size/BOM/short-file rules follow IniFile.cpp, Copyright(c) 2008-2020 DBCTRADO.
#include "IniInput.h"
#include <CoreFoundation/CoreFoundation.h>
#include <cerrno>
#include <cstdint>
#include <fcntl.h>
#include <memory>
#include <span>
#include <sys/stat.h>
#include <unistd.h>
#include <type_traits>
#include <utility>
#include <vector>

namespace TVTest::MacOS
{
namespace
{
constexpr std::size_t MaxFileSize = 0x100000; // CIniFile::MAX_FILE_SIZE

class InputFile
{
public:
	explicit InputFile(const std::filesystem::path &Path) : FD(open(Path.c_str(), O_RDONLY | O_CLOEXEC | O_NONBLOCK)) {}
	~InputFile() { if (FD >= 0) close(FD); }
	InputFile(const InputFile &) = delete;
	InputFile &operator=(const InputFile &) = delete;
	const int FD;
};

bool Decode(std::span<const std::uint8_t> Bytes, std::u16string &Text, IniEncoding Encoding)
{
	if (Bytes.size() >= 2 && Bytes[0] == 0xff && Bytes[1] == 0xfe) {
		Bytes = Bytes.subspan(2);
		if (Bytes.size() % 2 != 0)
			return false;
		Text.resize(Bytes.size() / 2);
		for (std::size_t i = 0; i < Text.size(); ++i)
			Text[i] = char16_t(Bytes[i * 2] | (unsigned(Bytes[i * 2 + 1]) << 8));
	} else {
		if (Bytes.size() >= 2 && Bytes[0] == 0xfe && Bytes[1] == 0xff)
			return false; // UTF-16BE is not the original UTF-16LE BOM format.
		if (Bytes.size() >= 3 && Bytes[0] == 0xef && Bytes[1] == 0xbb && Bytes[2] == 0xbf) {
			if (Encoding != IniEncoding::UTF8)
				return false;
			Bytes = Bytes.subspan(3);
		}
		if (Bytes.empty())
			return true;
		using StringPtr = std::unique_ptr<std::remove_pointer_t<CFStringRef>, decltype(&CFRelease)>;
		const CFStringEncoding encoding = Encoding == IniEncoding::UTF8
			? CFStringEncoding(kCFStringEncodingUTF8) : CFStringEncoding(kCFStringEncodingDOSJapanese);
		StringPtr text(CFStringCreateWithBytes(kCFAllocatorDefault, Bytes.data(), Bytes.size(), encoding, false), CFRelease);
		if (!text)
			return false;
		Text.resize(CFStringGetLength(text.get()));
		// Avoid aliasing char16_t storage through UniChar, even when both are 16 bits.
		for (std::size_t i = 0; i < Text.size(); ++i)
			Text[i] = CFStringGetCharacterAtIndex(text.get(), i);
	}
	// Reject malformed UTF-16 rather than accepting odd bytes or orphan surrogates.
	for (std::size_t i = 0; i < Text.size(); ++i) {
		const auto c = Text[i];
		if (c >= 0xd800 && c <= 0xdbff) {
			if (++i == Text.size() || Text[i] < 0xdc00 || Text[i] > 0xdfff)
				return false;
		} else if (c >= 0xdc00 && c <= 0xdfff) {
			return false;
		}
	}
	return true;
}
}

bool LoadIniText(const std::filesystem::path &Path, std::u16string *Text,
	std::error_code &Error, IniEncoding Encoding)
{
	const auto fail = [&](std::errc code) { Error = std::make_error_code(code); return false; };
	if (!Text || Path.empty() || Path.native().find('\0') != std::string::npos
			|| (Encoding != IniEncoding::Windows932 && Encoding != IniEncoding::UTF8))
		return fail(std::errc::invalid_argument);
	const InputFile file(Path);
	if (file.FD < 0) {
		Error = {errno, std::generic_category()};
		return false;
	}
	struct stat info;
	if (fstat(file.FD, &info) != 0) {
		Error = {errno, std::generic_category()};
		return false;
	}
	if (!S_ISREG(info.st_mode))
		return fail(std::errc::invalid_argument);
	if (info.st_size < 0 || static_cast<std::uint64_t>(info.st_size) > MaxFileSize)
		return fail(std::errc::file_too_large);
	std::u16string decoded;
	if (info.st_size > 2) {
		std::vector<std::uint8_t> bytes(static_cast<std::size_t>(info.st_size));
		std::size_t pos = 0;
		while (pos < bytes.size()) {
			const auto count = read(file.FD, bytes.data() + pos, bytes.size() - pos);
			if (count < 0) {
				Error = {errno, std::generic_category()};
				return false; // EINTR is reported; there is no unbounded retry.
			}
			if (count == 0)
				return fail(std::errc::io_error); // Truncated after the size snapshot.
			pos += static_cast<std::size_t>(count);
		}
		if (!Decode(bytes, decoded, Encoding))
			return fail(std::errc::illegal_byte_sequence);
	}
	*Text = std::move(decoded);
	Error.clear();
	return true;
}
}
