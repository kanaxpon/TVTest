// SPDX-License-Identifier: GPL-2.0-or-later
#include "Platform/macOS/IniInput.h"
#include "Platform/macOS/StyleInput.h"
#include "Platform/macOS/FontInput.h"
#include "Platform/macOS/ThemeFont.h"
#include "IniParsing.h"
#include "StyleParsing.h"
#include "StyleScaling.h"
#include "StyleLayout.h"
#include <map>
#include <array>
#include <type_traits>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <sys/stat.h>
#include <unistd.h>

namespace {
namespace Mac = TVTest::MacOS;
bool Check(bool condition, const char *message)
{
	if (!condition)
		std::cerr << message << '\n';
	return condition;
}

class Directory
{
public:
	Directory()
	{
		auto pattern = (std::filesystem::temp_directory_path() / "tvtest-ini-XXXXXX").string();
		if (!mkdtemp(pattern.data()))
			throw std::runtime_error("Cannot create INI test directory");
		Path = pattern;
	}
	~Directory() { std::error_code error; std::filesystem::remove_all(Path, error); }
	Directory(const Directory &) = delete;
	Directory &operator=(const Directory &) = delete;
	std::filesystem::path Path;
};

void Write(const std::filesystem::path &path, const std::string &bytes)
{
	std::ofstream file(path, std::ios::binary);
	file.write(bytes.data(), bytes.size());
	file.close();
	if (!file)
		throw std::runtime_error("Cannot write INI fixture");
}

std::string UTF16(const std::u16string &text)
{
	std::string bytes("\xff\xfe", 2);
	for (char16_t c : text) {
		bytes.push_back(static_cast<char>(c & 255));
		bytes.push_back(static_cast<char>(c >> 8));
	}
	return bytes;
}

bool Inputs(const std::filesystem::path &root, const char *upstream)
{
	bool ok = true;
	std::error_code error = std::make_error_code(std::errc::io_error);
	std::u16string text;
	const auto path = root / "設定 空白.ini";
	const std::u16string expected = u"[Styles]\r\nstatus-bar.item.padding.left=4\nname=日本語\nemoji=\U0001f4fa\n";
	Write(path, UTF16(expected));
	ok &= Check(Mac::LoadIniText(path, &text, error) && !error && text == expected, "UTF-16LE BOM/Japanese/surrogate input differs");
	int padding = 0;
	TVTest::Ini::VisitLines(std::u16string_view(text), [&](std::u16string_view line) {
		const auto entry = TVTest::Ini::SplitEntry(line);
		if (entry.first == u"status-bar.item.padding.left") {
			const auto value = TVTest::Style::ParseIntValue(entry.second);
			if (value)
				padding = TVTest::Style::ToPhysicalPixels(*value, 192).value_or(-1);
		}
	});
	ok &= Check(padding == 8, "File -> INI -> Style -> DPI pipeline failed");
	int applied = 0, loadedPadding = 0;
	ok &= Check(Mac::ReadStyleEntries(path, [&](std::u16string_view name, const auto &value) {
		++applied;
		if constexpr (std::is_same_v<std::decay_t<decltype(value)>, TVTest::Style::IntValue>) {
			if (name == u"status-bar.item.padding.left")
				loadedPadding = TVTest::Style::ToPhysicalPixels(value, 192).value_or(-1);
		}
	}, error) && applied == 1 && loadedPadding == 8, "Read Style file -> typed setter/DPI failed");
	Write(path, UTF16(u"[Styles]\npadding=4\npadding.left=2px\npadding.top=3pt\nsize.width=12\nsize.height=9px\nflag=TRUE\n[Settings]\nDPI=\"144\"\nDPI=192\nScaleFont=YES\nUseDarkMenu= true\nUseDarkMenu=no\nDarkDialog=\"NO\"\n[Settings]\nHandleDPIChanged=false\n"));
	int configuredDPI = 96, configurationPadding = 0;
	std::map<std::u16string, TVTest::Style::IntValue> dimensions;
	bool scale = false, dark = true, handle = true, useDark = true, styleFlag = true;
	ok &= Check(Mac::ReadStyleConfiguration(path, [&](std::u16string_view name, const auto &value) {
		if constexpr (std::is_same_v<std::decay_t<decltype(value)>, int>) {
			if (name == u"DPI") configuredDPI = value;
		} else {
			if (name == u"ScaleFont") scale = value;
			if (name == u"DarkDialog") dark = value;
			if (name == u"UseDarkMenu") useDark = value;
			if (name == u"HandleDPIChanged") handle = value;
		}
	}, [&](std::u16string_view name, const auto &value) {
		if constexpr (std::is_same_v<std::decay_t<decltype(value)>, TVTest::Style::IntValue>) {
			dimensions.insert_or_assign(std::u16string(name), value);
			if (name == u"padding") configurationPadding = TVTest::Style::ToPhysicalPixels(value, configuredDPI).value_or(-1);
		} else if constexpr (std::is_same_v<std::decay_t<decltype(value)>, bool>) {
			if (name == u"flag") styleFlag = value;
		}
	}, error) && configuredDPI == 144 && configurationPadding == 6 && scale && !dark && handle && useDark && !styleFlag,
		"Settings-first/first-key/bool/Style/DPI configuration pipeline differs");
	const auto lookup = [&](const std::u16string &name, TVTest::Style::IntValue *value) {
		const auto it = dimensions.find(name);
		if (it == dimensions.end()) return false;
		*value = it->second;
		return true;
	};
	TVTest::Style::Margins layout(7);
	TVTest::Style::Size icon(1, 1);
	ok &= Check(TVTest::Style::ReadMargins(std::u16string_view(u"padding"), &layout, lookup)
		&& TVTest::Style::ReadSize(std::u16string_view(u"size"), &icon, lookup)
		&& TVTest::Style::ToPhysicalPixels(layout.Left, configuredDPI) == 2
		&& TVTest::Style::ToPhysicalPixels(layout.Top, configuredDPI) == 6
		&& TVTest::Style::ToPhysicalPixels(layout.Right, configuredDPI) == 6
		&& TVTest::Style::ToPhysicalPixels(icon.Width, configuredDPI) == 18
		&& TVTest::Style::ToPhysicalPixels(icon.Height, configuredDPI) == 9,
		"File -> Settings/Style -> layout -> DPI pipeline differs");
	for (const auto value : {u"0", u"-1", u"2147483648", u"192px", u"bad"}) {
		const auto invalidDPI = std::u16string(u"[Settings]\nDPI=") + value + u"\nDPI=192\n";
		int updates = 0;
		Mac::ApplyStyleSettings(std::u16string_view(invalidDPI), [&](auto, const auto &) { ++updates; });
		ok &= Check(updates == 0, "Invalid first DPI fell through to a duplicate");
	}
	const std::string cp932 = "[Styles]\nname=\x93\xfa\x96\x7b\x8c\xea\nextra=\x81\x60\x87\x40\xfa\x40\\\n";
	Write(path, cp932);
	ok &= Check(Mac::LoadIniText(path, &text, error) && text == u"[Styles]\nname=日本語\nextra=\uff5e\u2460\u2170\\\n", "Windows CP932/vendor character mapping differs");
	const std::string utf8 = "[Styles]\nname=日本語\nemoji=📺\n";
	Write(path, utf8);
	ok &= Check(Mac::LoadIniText(path, &text, error, Mac::IniEncoding::UTF8)
		&& text == u"[Styles]\nname=日本語\nemoji=\U0001f4fa\n", "Explicit UTF-8 decoding failed");
	Write(path, std::string("\xef\xbb\xbf") + utf8);
	ok &= Check(Mac::LoadIniText(path, &text, error, Mac::IniEncoding::UTF8) && text.starts_with(u"[Styles]"), "Explicit UTF-8 BOM retained");
	for (const auto &bytes : {std::string(), std::string("a"), std::string("ab"), std::string("\xff\xfe", 2)}) {
		Write(path, bytes);
		ok &= Check(Mac::LoadIniText(path, &text, error) && text.empty() && !error, "Original <=2 byte empty-file rule changed");
	}
	Write(path, std::string(0x100000, 'x'));
	ok &= Check(Mac::LoadIniText(path, &text, error) && text.size() == 0x100000, "Exact original 1MiB limit rejected");
	std::filesystem::create_symlink(path.filename(), root / "link.ini");
	ok &= Check(Mac::LoadIniText(root / "link.ini", &text, error) && text.size() == 0x100000, "Regular-file symlink rejected");
	ok &= Check(Mac::LoadIniText(upstream, &text, error) && text.starts_with(u";; TVTest スタイル設定ファイル"), "Original CP932 Style file could not be decoded");
	int styles = 0, entries = 0;
	TVTest::Ini::VisitLines(std::u16string_view(text), [&](std::u16string_view line) {
		if (auto name = TVTest::Ini::GetSectionName(line)) {
			if (*name == u"Styles") ++styles;
		} else if (!TVTest::Ini::SplitEntry(line).first.empty()) {
			++entries;
		}
	});
	ok &= Check(styles == 1 && entries == 0, "Loaded Style file enabled comments or lost section");
	return ok;
}

bool Failures(const std::filesystem::path &root)
{
	bool ok = true;
	const auto path = root / "bad.ini";
	std::u16string text = u"unchanged";
	std::error_code error;
	const auto rejected = [&](const std::string &bytes, Mac::IniEncoding encoding = Mac::IniEncoding::Windows932) {
		Write(path, bytes);
		return !Mac::LoadIniText(path, &text, error, encoding) && error == std::errc::illegal_byte_sequence && text == u"unchanged";
	};
	ok &= Check(rejected(std::string("a=\x81", 3)), "Incomplete CP932 accepted");
	ok &= Check(rejected("a=\xc0\xaf", Mac::IniEncoding::UTF8), "Invalid UTF-8 accepted");
	ok &= Check(rejected("\xff\xfe\x61"), "Odd UTF-16 payload accepted");
	ok &= Check(rejected(UTF16(std::u16string(1, char16_t(0xd800))))
		&& rejected(UTF16(std::u16string(1, char16_t(0xdc00)))), "Orphan UTF-16 surrogate accepted");
	ok &= Check(rejected(std::string("\xfe\xff\0x", 4)), "Unsupported UTF-16BE accepted");
	ok &= Check(rejected("\xef\xbb\xbfkey=1"), "UTF-8 BOM silently guessed in CP932 mode");
	Write(path, std::string(0x100001, 'x'));
	ok &= Check(!Mac::LoadIniText(path, &text, error) && error == std::errc::file_too_large && text == u"unchanged", "Oversized INI accepted or output changed");
	int calls = 0;
	ok &= Check(!Mac::ReadStyleEntries(root / "missing", [&](auto, const auto &) { ++calls; }, error)
		&& calls == 0, "Failed file load applied partial Style values");
	ok &= Check(!Mac::LoadIniText(root / "missing", &text, error) && error == std::errc::no_such_file_or_directory
		&& text == u"unchanged", "Missing-file error lost");
	ok &= Check(!Mac::LoadIniText(root, &text, error) && error == std::errc::invalid_argument, "Directory accepted");
	const auto fifo = root / "input.fifo";
	ok &= Check(mkfifo(fifo.c_str(), 0600) == 0, "Cannot create FIFO fixture");
	ok &= Check(!Mac::LoadIniText(fifo, &text, error) && error == std::errc::invalid_argument, "FIFO accepted or blocked");
	ok &= Check(!Mac::LoadIniText(path, nullptr, error) && error == std::errc::invalid_argument
		&& !Mac::LoadIniText({}, &text, error) && error == std::errc::invalid_argument
		&& !Mac::LoadIniText(path, &text, error, static_cast<Mac::IniEncoding>(99)), "Invalid INI arguments accepted");
	ok &= Check(!Mac::LoadIniText(std::filesystem::path(std::string("a\0b", 3)), &text, error)
		&& error == std::errc::invalid_argument && text == u"unchanged", "NUL path accepted or failed output changed");
	Write(path, "key=1");
	ok &= Check(Mac::LoadIniText(path, &text, error) && !error && text == u"key=1", "Successful load retained old error");
	return ok;
}
}

bool FontInputs(const std::filesystem::path &root)
{
	const auto path = root / "font.ini";
	std::array<std::u16string, 4> values;
	int calls = 0;
	const auto set = [&](std::size_t index, std::u16string_view value) { ++calls; values[index] = value; };
	std::error_code error;
	Write(path, UTF16(u"[Status]\nFont=\" 日本語 , -18,,0x7\"\nFont=ignored,1\n[Status]\nFont=other,2\n"));
	bool ok = Check(Mac::ReadFontSettingFields(path, u"status", u"font", set, error) && !error && calls == 3
		&& values[0] == u"日本語 " && values[1] == u"-18" && values[2].empty() && values[3] == u"0x7",
		"Font file first-key/section/quotes/fields differ");
	const auto saved = values;
	calls = 0;
	Write(path, "[Status]\nFont=,18,700,1\nFont=valid,20\n");
	ok &= Check(!Mac::ReadFontSettingFields(path, u"Status", u"Font", set, error)
		&& error == std::errc::invalid_argument && calls == 0 && values == saved, "Invalid first font notified setters");
	ok &= Check(!Mac::ReadFontSettingFields(root / "missing-font", u"Status", u"Font", set, error)
		&& error && calls == 0 && values == saved, "Failed font I/O changed fields");
	Write(path, "[Other]\nFont=Arial,18\n");
	ok &= Check(!Mac::ReadFontSettingFields(path, u"Status", u"Font", set, error) && calls == 0, "Missing section accepted");
	Write(path, "[Status]\nFont=" + std::string(70, 'a') + ",99\n");
	ok &= Check(Mac::ReadFontSettingFields(path, u"Status", u"Font", set, error) && !error && calls == 1
		&& values[0] == std::u16string(63, u'a') && values[1] == saved[1], "Font fixed-buffer truncation order differs");
	calls = 0;
	Write(path, UTF16(u"[Status]\nFont=" + std::u16string(62, u'a') + u"\U0001f4fa,18\n"));
	ok &= Check(Mac::ReadFontSettingFields(path, u"Status", u"Font", set, error) && calls == 1
		&& values[0].size() == 63 && values[0].back() == 0xd83d,
		"Font truncation normalized UTF-16 instead of preserving the original code-unit limit");
	using TVTest::Style::IntValue;
	using TVTest::Style::UnitType;
	IntValue size(99, UnitType::PhysicalPixel);
	bool explicitSize = false;
	Write(path, "[Status]\nFont.PointSize=0\nFont.PointSize=12\n");
	ok &= Check(Mac::ReadFontSizeSetting(path, u"Status", u"Font", -18, 0, &size, &explicitSize, error)
		&& !error && explicitSize && size == IntValue(0, UnitType::Undefined), "Explicit zero incorrectly fell back");
	Write(path, "[Status]\nFont.PointSize=invalid\n");
	ok &= Check(Mac::ReadFontSizeSetting(path, u"Status", u"Font", -18, 96, &size, &explicitSize, error)
		&& explicitSize && size == IntValue(0, UnitType::Undefined), "Nonempty invalid point size treated as absent");
	Write(path, "[Status]\nFont.PointSize=\"-12tail\"\n");
	ok &= Check(Mac::ReadFontSizeSetting(path, u"Status", u"Font", -18, 96, &size, &explicitSize, error)
		&& explicitSize && size == IntValue(-12, UnitType::Point), "Explicit partial negative conversion changed");
	Write(path, "[Status]\nFont.PointSize=\n");
	ok &= Check(Mac::ReadFontSizeSetting(path, u"Status", u"Font", -18, 96, &size, &explicitSize, error)
		&& !explicitSize && size == IntValue(14, UnitType::Point), "Empty point size failed to use height");
	Write(path, "[Other]\nFont.PointSize=20\n");
	ok &= Check(Mac::ReadFontSizeSetting(path, u"Status", u"Font", 18, 96, &size, nullptr, error)
		&& size == IntValue(14, UnitType::Point), "Missing point section failed to use height");
	const auto oldSize = size;
	explicitSize = true;
	ok &= Check(!Mac::ReadFontSizeSetting(path, u"Status", u"Font", 18, 0, &size, &explicitSize, error)
		&& error == std::errc::invalid_argument && size == oldSize && explicitSize,
		"Invalid fallback modified font size state");
	ok &= Check(!Mac::ReadFontSizeSetting(root / "missing-size", u"Status", u"Font", 18, 96, &size, &explicitSize, error)
		&& error && size == oldSize && explicitSize, "Failed point size I/O modified outputs");
	ok &= Check(!Mac::ReadFontSizeSetting(path, u"Status", u"Font", (std::numeric_limits<int>::min)(), 72,
		&size, &explicitSize, error) && error == std::errc::result_out_of_range && size == oldSize && explicitSize,
		"Overflowing font size changed outputs");
	ok &= Check(!Mac::ReadFontSizeSetting(path, u"Status", u"Font", 18, 96, nullptr, &explicitSize, error)
		&& error == std::errc::invalid_argument && explicitSize, "Null font size output accepted");
	Write(path, "[Status]\nFont.PointSize=\"   \"\n");
	ok &= Check(Mac::ReadFontSizeSetting(path, u"Status", u"Font", 18, 0, &size, &explicitSize, error)
		&& !error && explicitSize && size == IntValue(0, UnitType::Undefined), "Quoted whitespace incorrectly fell back");
	TVTest::Style::Font font;
	font.LogFont.lfHeight = -24; font.LogFont.lfWidth = 9; font.LogFont.lfWeight = 900;
	font.LogFont.lfItalic = 7; font.LogFont.lfUnderline = 3; font.LogFont.lfQuality = 6;
	std::copy_n(u"Previous", 9, font.LogFont.lfFaceName);
	const auto initial = font;
	Write(path, "[Status]\nFont=Arial,,,0x7\nFontSize=-99\nFontWeight=100\n");
	ok &= Check(Mac::ReadFontSettings(path,u"Status",u"Font",&font,true,96,&explicitSize,error)
		&& font.LogFont.lfHeight == -24 && font.LogFont.lfWidth == 0 && font.LogFont.lfWeight == 400
		&& font.LogFont.lfItalic == 1 && font.LogFont.lfUnderline == 1 && font.LogFont.lfStrikeOut == 1
		&& font.LogFont.lfQuality == 1 && font.Size.Value == 18 && !explicitSize,
		"Primary resets/empty fields/legacy precedence differ");
	font = initial;
	Write(path, "[Status]\nFont= ,18\nFontName=Arial\n");
	ok &= Check(Mac::ReadFontSettings(path,u"Status",u"Font",&font,true,96,nullptr,error)
		&& font.LogFont.lfHeight == -24 && font.LogFont.lfWidth == 9 && font.LogFont.lfWeight == 900
		&& font.LogFont.lfItalic == 7 && font.LogFont.lfUnderline == 0 && font.LogFont.lfQuality == 1,
		"Legacy Name incorrectly reset width/weight/italic");
	font = initial;
	Write(path, "[Status]\nFontSize=-16\nFontWeight=700tail\nFontItalic=257\nFont.PointSize=0\n");
	ok &= Check(Mac::ReadFontSettings(path,u"Status",u"Font",&font,true,0,&explicitSize,error)
		&& font.LogFont.lfHeight == -16 && font.LogFont.lfWidth == 0 && font.LogFont.lfWeight == 700
		&& font.LogFont.lfItalic == 1 && font.Size.Unit == TVTest::Style::UnitType::Undefined && explicitSize,
		"Independent legacy numeric/byte conversion/explicit zero differ");
	font = initial;
	Write(path, "[Status]\nFontName=Ignored\nFontSize=-16\n");
	ok &= Check(Mac::ReadFontSettings(path,u"Status",u"Font",&font,false,96,&explicitSize,error)
		&& font.LogFont.lfWidth == 9 && font.LogFont.lfHeight == -24 && font.Size.Value == 18,
		"Disabled compatibility applied legacy fields");
	Write(path, UTF16(u"[Status]\nFont=Arial," + std::u16string(50,u'0') + u"7\nFont.PointSize=9\n"));
	ok &= Check(Mac::ReadFontSettings(path,u"Status",u"Font",&font,true,96,&explicitSize,error)
		&& font.LogFont.lfHeight == 7 && font.Size.Value == 9, "Font integer incorrectly used 15-code-unit cap");
	Write(path, UTF16(u"[Status]\nFont=" + std::u16string(30,u'A') + u"\U0001f4fa,-18,400,0\n"));
	ok &= Check(Mac::ReadFontSettings(path,u"Status",u"Font",&font,true,96,&explicitSize,error)
		&& font.LogFont.lfFaceName[30] == 0xd83d && font.LogFont.lfFaceName[31] == 0,
		"Font face truncation normalized UTF-16 code units");
	const auto invalidFace = Mac::CreateThemeFont(font,96,error);
	ok &= Check(!invalidFace && error == std::errc::invalid_argument, "OS font selection accepted a split surrogate face");
	if (invalidFace) CFRelease(invalidFace);
	font = initial;
	font.Size = TVTest::Style::IntValue(18,TVTest::Style::UnitType::Point);
	Write(path, "[Status]\nFont=Arial,-16,700,1\nFont.PointSize=12\n");
	ok &= Check(Mac::ReadFontSettings(path,u"Status",u"Font",&font,true,96,&explicitSize,error),
		"Cannot read end-to-end font fixture");
	const auto nativeFont = Mac::CreateThemeFont(font,192,error);
	ok &= Check(nativeFont && !error && CTFontGetSize(nativeFont) == 32
		&& (CTFontGetSymbolicTraits(nativeFont) & (kCTFontBoldTrait | kCTFontItalicTrait)) == (kCTFontBoldTrait | kCTFontItalicTrait),
		"INI/shared font/physical DPI/CoreText connection differs");
	if (nativeFont) CFRelease(nativeFont);
	font = initial;
	font.Size = TVTest::Style::IntValue(18,TVTest::Style::UnitType::Point);
	Write(path, "[Status]\nFontName=Ignored\nFontSize=-16\n");
	const auto beforeFailure = font;
	explicitSize = true;
	ok &= Check(!Mac::ReadFontSettings(path,u"Status",u"Font",&font,true,0,&explicitSize,error)
		&& font == beforeFailure && explicitSize, "Failed full font resolution changed outputs");
	ok &= Check(!Mac::ReadFontSettings(root/"missing-font",u"Status",u"Font",&font,true,96,&explicitSize,error)
		&& font == beforeFailure && explicitSize, "Failed full font I/O changed outputs");
	ok &= Check(!Mac::ReadFontSettings(path,u"Status",u"Font",nullptr,true,96,&explicitSize,error)
		&& error == std::errc::invalid_argument && explicitSize, "Null full font output accepted");
	Write(path, "[Other]\nx=1\n");
	ok &= Check(Mac::ReadFontSettings(path,u"Status",u"Font",&font,true,96,&explicitSize,error)
		&& font.Size.Value == 18 && !explicitSize, "Missing font keys should retain fields and resolve size");
	return ok;
}

int main(int argc, char **argv)
{
	if (argc != 2)
		return 1;
	try {
		Directory directory;
		bool ok = Inputs(directory.Path, argv[1]);
		ok &= Failures(directory.Path);
		ok &= FontInputs(directory.Path);
		return ok ? 0 : 1;
	} catch (const std::exception &error) {
		std::cerr << error.what() << '\n';
		return 1;
	}
}
