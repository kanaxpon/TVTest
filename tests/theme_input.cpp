// SPDX-License-Identifier: GPL-2.0-or-later
#include "Platform/macOS/ThemeInput.h"
#include "Platform/macOS/ThemeDraw.h"
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <stdexcept>
#include <unistd.h>

namespace {
namespace Mac = TVTest::MacOS;
using Color = TVTest::Theme::ThemeColor;
bool Check(bool ok, const char *message) { if (!ok) std::cerr << message << '\n'; return ok; }
class Fixture
{
public:
	Fixture()
	{
		auto pattern = (std::filesystem::temp_directory_path() / "tvtest-theme-XXXXXX").string();
		if (!mkdtemp(pattern.data())) throw std::runtime_error("Cannot create theme test directory");
		Directory = pattern;
		Path = Directory / "color.httheme";
	}
	~Fixture() { std::error_code error; std::filesystem::remove_all(Directory, error); }
	Fixture(const Fixture &) = delete;
	Fixture &operator=(const Fixture &) = delete;
	void Write(const char *text)
	{
		std::ofstream file(Path, std::ios::binary);
		file << text; file.close();
		if (!file) throw std::runtime_error("Cannot write theme fixture");
	}
	std::filesystem::path Directory, Path;
};

bool InputRules()
{
	Fixture file;
	file.Write("[ColorScheme]\nStatusBack=\"#12aBf0suffix\"\nstatusback=#ffffff\nBad=#123\nBad=#123456\nPartial=#1gG1f!\nSpace= #123456\n[ColorScheme]\nLater=#123456\n");
	const std::u16string_view names[] = {u"Partial", u"statusBACK", u"Bad", u"Space", u"Later", u"Missing"};
	std::map<std::u16string, Color> colors;
	std::u16string order;
	std::error_code error = std::make_error_code(std::errc::io_error);
	const auto set = [&](auto name, const auto &color) { colors[std::u16string(name)] = color; order += name; };
	bool ok = Check(Mac::ReadColorSchemeColors(file.Path, names, set, error) && !error
		&& colors.size() == 2 && colors.at(u"Partial") == Color(1, 0, 15)
		&& colors.at(u"statusBACK") == Color(0x12, 0xab, 0xf0) && order == u"PartialstatusBACK",
		"Theme color first-key/section/quotes/prefix/order/legacy-hex rule differs");
	colors.clear();
	file.Write("[Other]\nx=#123456\n");
	ok &= Check(Mac::ReadColorSchemeColors(file.Path, names, set, error) && colors.empty(), "Missing ColorScheme emitted colors");
	file.Write("[ColorScheme]\nStatusBack=#123456\n");
	ok &= Check(Mac::ReadColorSchemeColors(file.Path, {}, set, error) && colors.empty(), "Empty requested keys emitted colors");
	ok &= Check(!Mac::ReadColorSchemeColors(file.Directory / "missing", names, set, error) && error && colors.empty(), "Read failure called setter");
	return ok;
}

bool UpstreamThemes(const std::filesystem::path &directory)
{
	bool ok = true;
	int count = 0;
	const std::u16string_view names[] = {u"StatusBack"};
	for (const auto &entry : std::filesystem::directory_iterator(directory)) {
		if (entry.path().extension() != ".httheme") continue;
		int calls = 0;
		std::error_code error;
		ok &= Check(Mac::ReadColorSchemeColors(entry.path(), names, [&](auto, const auto &color) {
			++calls;
			ok &= Check(color.Alpha == 255, "File color unexpectedly transparent");
			if (entry.path().filename() == "Classic.httheme")
				ok &= Check(color == Color(0xdd, 0xdd, 0xdd), "Original Classic color changed");
		}, error) && calls == 1, "Original theme StatusBack input failed");
		++count;
	}
	return Check(count == 21, "Expected 21 fixed upstream themes") && ok;
}

bool FileToPixels(const std::filesystem::path &directory)
{
	Color color;
	std::error_code error;
	const std::u16string_view names[] = {u"StatusBack"};
	if (!Mac::ReadColorSchemeColors(directory / "Classic.httheme", names, [&](auto, const auto &value) { color = value; }, error))
		return Check(false, "Classic theme read failed");
	bool ok = true;
	for (int scale : {1, 2}) {
		std::array<unsigned char, 8 * 8 * 4> pixels{};
		const auto space = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
		if (!space) throw std::runtime_error("Cannot create color space");
		const auto context = CGBitmapContextCreate(pixels.data(), 4 * scale, 4 * scale, 8, 4 * scale * 4, space,
			static_cast<CGBitmapInfo>(kCGImageAlphaPremultipliedLast) | static_cast<CGBitmapInfo>(kCGBitmapByteOrder32Big));
		CGColorSpaceRelease(space);
		if (!context) throw std::runtime_error("Cannot create theme bitmap");
		const std::unique_ptr<CGContext, decltype(&CGContextRelease)> owned(context, CGContextRelease);
		CGContextTranslateCTM(context, 0, 4 * scale);
		CGContextScaleCTM(context, scale, -scale);
		ok &= Check(Mac::DrawThemePixels(context, CGRectMake(1, 1, 2, 2), scale, TVTest::Theme::SolidStyle(color)), "Loaded color drawing failed");
		const auto offset = (1 * (4 * scale) + 1) * 4;
		ok &= Check(pixels[offset] == 0xdd && pixels[offset + 1] == 0xdd && pixels[offset + 2] == 0xdd
			&& pixels[offset + 3] == 255 && pixels[3] == 0, "File -> theme -> physical pixel color/extent differs");
	}
	return ok;
}
}
int main(int argc, char **argv)
{
	try {
		if (argc != 2) return 2;
		bool ok = InputRules(); ok &= UpstreamThemes(argv[1]); ok &= FileToPixels(argv[1]);
		return ok ? 0 : 1;
	} catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
