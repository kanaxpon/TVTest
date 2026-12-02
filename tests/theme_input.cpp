// SPDX-License-Identifier: GPL-2.0-or-later
#include "Platform/macOS/ThemeInput.h"
#include "Platform/macOS/ThemeDraw.h"
#include "ColorSchemeFallback.h"
#include "ColorSchemeStyle.h"
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <stdexcept>
#include <unistd.h>
#include <type_traits>
#include <vector>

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

bool StyleInputs()
{
	namespace T = TVTest::Theme;
	Fixture file;
	file.Write("[ColorScheme]\nFillStyle=\"SoLiD\"\nFillType=gradient\nBadStyle= solid\nGradient=invalid\nGradient=glossy\nDirection=VERTICAL-MIRROR\nEdge=none\n[Styles]\nEdge=solid\n[Style]\nEdge=RAISED\nEdge=sunken\n");
	const std::u16string_view fills[] = {u"FillStyle", u"BadStyle", u"Missing"};
	const std::u16string_view gradients[] = {u"Gradient"}, directions[] = {u"Direction"}, borders[] = {u"Edge"};
	const Mac::ColorSchemeStyleKeys keys{fills, gradients, directions, borders};
	T::FillType fill = T::FillType::None;
	T::GradientType gradient = T::GradientType::Interlaced;
	T::GradientDirection direction = T::GradientDirection::Horz;
	T::BorderType border = T::BorderType::None;
	std::vector<std::u16string> order;
	const auto set = [&](auto name, auto value) {
		order.emplace_back(name);
		using V = decltype(value);
		if constexpr (std::is_same_v<V, T::FillType>) fill = value;
		else if constexpr (std::is_same_v<V, T::GradientType>) gradient = value;
		else if constexpr (std::is_same_v<V, T::GradientDirection>) direction = value;
		else if constexpr (std::is_same_v<V, T::BorderType>) border = value;
	};
	std::error_code error = std::make_error_code(std::errc::io_error);
	bool ok = Check(Mac::ReadColorSchemeStyles(file.Path, keys, set, error) && !error
		&& fill == T::FillType::Solid && gradient == T::GradientType::Interlaced
		&& direction == T::GradientDirection::VertMirror && border == T::BorderType::Raised
		&& order == std::vector<std::u16string>{u"FillStyle", u"Direction", u"Edge"},
		"Typed style first-key/quotes/order/section/default rules differ");
	order.clear();
	file.Write("[ColorScheme]\nFillType=solid\n");
	ok &= Check(Mac::ReadColorSchemeStyles(file.Path, keys, set, error) && order.empty(), "Type key aliased to Style or missing value emitted");
	ok &= Check(!Mac::ReadColorSchemeStyles(file.Directory / "missing", keys, set, error) && error && order.empty(), "Failed read emitted styles");
	return ok;
}

bool FileColorFallbacks()
{
	namespace D = TVTest::ColorSchemeData;
	Fixture file;
	file.Write("[ColorScheme]\nStatusBack=#0a141e\nStatusBack2=#1e3c5a\n");
	std::array<Color, D::NUM_COLORS> colors;
	std::bitset<D::NUM_COLORS> loaded;
	const std::u16string_view names[] = {u"StatusBack", u"StatusBack2"};
	std::error_code error;
	if (!Mac::ReadColorSchemeColors(file.Path, names, [&](auto name, Color value) {
		const auto index = name == u"StatusBack" ? D::COLOR_STATUSBACK1 : D::COLOR_STATUSBACK2;
		colors[index] = value; loaded.set(index);
	}, error)) return Check(false, "Fallback fixture read failed");
	D::ApplyColorFallbacks(std::span(colors), loaded, [](Color a, Color b) { return TVTest::Theme::MixColor(a, b); });
	return Check(loaded.test(D::COLOR_STATUSBORDER) && colors[D::COLOR_STATUSBORDER] == Color(19, 39, 59)
		&& loaded.test(D::COLOR_STATUSBOTTOMITEMBORDER) && colors[D::COLOR_STATUSBOTTOMITEMBORDER] == Color(30, 60, 90),
		"File -> explicit colors -> ordered copy/mix fallback differs");
}

bool ResolvedFillInputs()
{
	namespace D = TVTest::ColorSchemeData;
	namespace T = TVTest::Theme;
	Fixture file;
	std::array<T::FillStyle, D::NUM_GRADIENTS> fills;
	file.Write("[ColorScheme]\nTitleBarBackGradient=glossy\nTitleBarBackGradientDirection=horizontal\nTitleBarIconBackGradient= bad\n[ColorScheme]\nTitleBarIconBackGradient=interlaced\n");
	std::error_code error;
	bool ok = Check(Mac::ReadColorSchemeFillSettings(file.Path, std::span(fills), error) && !error
		&& fills[D::GRADIENT_TITLEBARBACK].Gradient.Type == T::GradientType::Glossy
		&& fills[D::GRADIENT_TITLEBARICON].Gradient.Type == T::GradientType::Normal
		&& fills[D::GRADIENT_TITLEBARICON].Gradient.Direction == T::GradientDirection::Horz,
		"File -> resolved defaults/absence vs invalid/first-section differs");
	const auto saved = fills;
	ok &= Check(!Mac::ReadColorSchemeFillSettings(file.Directory / "missing", std::span(fills), error) && error && fills == saved,
		"Failed resolved read changed fills");
	file.Write("[Style]\nx=solid\n");
	ok &= Check(!Mac::ReadColorSchemeFillSettings(file.Path, std::span(fills), error)
		&& error == std::errc::invalid_argument && fills == saved, "Missing ColorScheme changed fills");
	file.Write("[ColorScheme]\n");
	ok &= Check(Mac::ReadColorSchemeFillSettings(file.Path, std::span(fills), error) && !error
		&& fills[D::GRADIENT_TITLEBARBACK].Gradient.Type == T::GradientType::Normal, "Empty section did not reset original settings defaults");
	return ok;
}

bool HeaderInputs()
{
	Fixture file;
	file.Write("[ColorScheme]\nName=\" 日本語 テーマ \"\nNAME=ignored\nBase=LIGHT\nBase=dark\n");
	std::u16string name = u"old";
	bool light = false;
	std::error_code error;
	bool ok = Check(Mac::ReadColorSchemeHeader(file.Path, name, light, error, Mac::IniEncoding::UTF8)
		&& !error && name == u" 日本語 テーマ " && light, "Theme header first-key/quoted-name/Base differs");
	file.Write("[ColorScheme]\nBase= dark\nBase=dark\n");
	ok &= Check(Mac::ReadColorSchemeHeader(file.Path, name, light, error) && light && name == u" 日本語 テーマ ", "Invalid/missing header overwrote defaults");
	file.Write("[ColorScheme]\nName=\"\"\nBase=dark\n");
	ok &= Check(Mac::ReadColorSchemeHeader(file.Path, name, light, error) && name.empty() && !light, "Empty name or dark base differs");
	const auto longName = std::string("[ColorScheme]\nName=") + std::string(200, 'n') + "\n";
	file.Write(longName.c_str());
	ok &= Check(Mac::ReadColorSchemeHeader(file.Path, name, light, error) && name.size() == 127, "Original header name buffer limit differs");
	const auto saved = name;
	file.Write("[Styles]\nx=1\n");
	ok &= Check(!Mac::ReadColorSchemeHeader(file.Path, name, light, error) && error == std::errc::invalid_argument && name == saved && !light,
		"Missing ColorScheme header mutated outputs");
	ok &= Check(!Mac::ReadColorSchemeHeader(file.Directory / "missing", name, light, error) && error && name == saved && !light,
		"Failed header input mutated outputs");
	return ok;
}

bool WholeSchemeInputs(const std::filesystem::path &directory)
{
	namespace D = TVTest::ColorSchemeData;
	namespace T = TVTest::Theme;
	std::array<Color, D::NUM_COLORS> colors;
	std::array<T::FillStyle, D::NUM_GRADIENTS> fills;
	std::array<T::BorderType, D::NUM_BORDERS> borders;
	std::bitset<D::NUM_COLORS> loaded;
	D::StateView<Color, T::FillStyle> state{colors, loaded, fills, borders};
	std::u16string name;
	bool light = false;
	std::error_code error;
	bool ok = true;
	int count = 0;
	for (const auto &entry : std::filesystem::directory_iterator(directory)) {
		if (entry.path().extension() != ".httheme") continue;
		D::SetDefaultValues(state, D::ToThemeColor); name.clear(); light = false;
		ok &= Check(Mac::ReadColorScheme(entry.path(), state, name, light, error) && !error && !name.empty(), "Whole original theme input failed");
		if (entry.path().filename() == "Classic.httheme")
			ok &= Check(light && name == u"Classic" && colors[D::COLOR_STATUSBACK1] == Color(0xdd, 0xdd, 0xdd)
				&& colors[D::COLOR_STATUSBACK2] == Color(0xbb, 0xbb, 0xbb)
				&& borders[D::BORDER_STATUSHIGHLIGHT] == T::BorderType::Solid, "Classic full pipeline values differ");
		++count;
	}
	const auto oldColors = colors; const auto oldFills = fills; const auto oldBorders = borders; const auto oldLoaded = loaded;
	const auto oldName = name; const bool oldLight = light;
	Fixture file; file.Write("[Styles]\nx=1\n");
	ok &= Check(!Mac::ReadColorScheme(file.Path, state, name, light, error) && error == std::errc::invalid_argument
		&& colors == oldColors && fills == oldFills && borders == oldBorders && loaded == oldLoaded && name == oldName && light == oldLight,
		"Missing full scheme section modified outputs");
	ok &= Check(!Mac::ReadColorScheme(file.Directory / "missing", state, name, light, error) && error
		&& colors == oldColors && fills == oldFills && borders == oldBorders && loaded == oldLoaded && name == oldName && light == oldLight,
		"Full scheme I/O failure modified outputs");
	file.Write("[ColorScheme]\nName=Reload\n");
	colors[D::COLOR_STATUSBACK1] = Color(1, 2, 3);
	ok &= Check(Mac::ReadColorScheme(file.Path, state, name, light, error) && name == u"Reload"
		&& colors[D::COLOR_STATUSBACK1] == Color(1, 2, 3) && !loaded.test(D::COLOR_STATUSBACK1), "Full reload unexpectedly used SetDefault");
	return Check(count == 21, "Expected 21 full theme fixtures") && ok;
}

bool SchemeFileBoundary()
{
	namespace D = TVTest::ColorSchemeData;
	namespace T = TVTest::Theme;
	Fixture file;
	file.Path = file.Directory / "." / "日本語.theme.httheme";
	file.Write("[ColorScheme]\nName=\"\"\nBase=light\nStatusBack=#123456\n");
	std::array<Color, D::NUM_COLORS> colors;
	std::array<T::FillStyle, D::NUM_GRADIENTS> fills;
	std::array<T::BorderType, D::NUM_BORDERS> borders;
	std::bitset<D::NUM_COLORS> loaded;
	D::StateView<Color, T::FillStyle> state{colors, loaded, fills, borders};
	D::SetDefaultValues(state, D::ToThemeColor);
	std::u16string name = u"old"; bool light = false;
	std::filesystem::path loadedPath = "old.httheme";
	std::error_code error;
	bool ok = Check(Mac::ReadColorSchemeFile(file.Path, state, name, light, loadedPath, error) && !error
		&& name == u"日本語.theme" && light && loadedPath.native() == file.Path.native()
		&& colors[D::COLOR_STATUSBACK1] == Color(0x12, 0x34, 0x56), "File boundary name/path/full-values differ");
	file.Write("[ColorScheme]\n");
	name = u"retained";
	ok &= Check(Mac::ReadColorSchemeFile(file.Path, state, name, light, loadedPath, error) && name == u"retained", "Retained name replaced by path");
	file.Write("[ColorScheme]\nName=\" \"\n");
	ok &= Check(Mac::ReadColorSchemeFile(file.Path, state, name, light, loadedPath, error) && name == u" ", "Whitespace name trimmed/fallback applied");
	const auto savedColors = colors; const auto savedFills = fills; const auto savedBorders = borders; const auto savedLoaded = loaded;
	const auto savedName = name; const auto savedPath = loadedPath; const bool savedLight = light;
	file.Write("[Other]\nx=1\n");
	ok &= Check(!Mac::ReadColorSchemeFile(file.Path, state, name, light, loadedPath, error) && error == std::errc::invalid_argument
		&& colors == savedColors && fills == savedFills && borders == savedBorders && loaded == savedLoaded
		&& name == savedName && light == savedLight && loadedPath == savedPath, "Missing section changed path/file state");
	ok &= Check(!Mac::ReadColorSchemeFile(file.Directory / "missing", state, name, light, loadedPath, error) && error
		&& loadedPath == savedPath && colors == savedColors && name == savedName, "Failed file read changed state");
	file.Path = file.Directory / (std::string(130, 'a') + ".httheme");
	file.Write("[ColorScheme]\nName=\"\"\n");
	ok &= Check(Mac::ReadColorSchemeFile(file.Path, state, name, light, loadedPath, error) && name == std::u16string(127, u'a'), "Long basename truncation order differs");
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
		std::array<TVTest::Theme::FillStyle, TVTest::ColorSchemeData::NUM_GRADIENTS> fills;
		ok &= Check(Mac::ReadColorSchemeFillSettings(entry.path(), std::span(fills), error), "Original theme resolved settings input failed");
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
	namespace T = TVTest::Theme;
	Fixture styleFile;
	styleFile.Write("[ColorScheme]\nFillStyle=gradient\nGradient=normal\nDirection=vertical-mirror\n[Style]\nEdge=solid\n");
	const std::u16string_view fills[] = {u"FillStyle"}, gradients[] = {u"Gradient"}, directions[] = {u"Direction"}, borders[] = {u"Edge"};
	T::BackgroundStyle background;
	background.Fill.Gradient.Color1 = background.Fill.Gradient.Color2 = color;
	background.Border.Color = Color(255, 0, 0);
	int calls = 0;
	if (!Mac::ReadColorSchemeStyles(styleFile.Path, {fills, gradients, directions, borders}, [&](auto, auto value) {
		++calls;
		using V = decltype(value);
		if constexpr (std::is_same_v<V, T::FillType>) background.Fill.Type = value;
		else if constexpr (std::is_same_v<V, T::GradientType>) background.Fill.Gradient.Type = value;
		else if constexpr (std::is_same_v<V, T::GradientDirection>) background.Fill.Gradient.Direction = value;
		else if constexpr (std::is_same_v<V, T::BorderType>) background.Border.Type = value;
	}, error) || calls != 4)
		return Check(false, "Background style file read failed");
	namespace D = TVTest::ColorSchemeData;
	std::array<Color, D::NUM_COLORS> allColors;
	std::array<T::FillStyle, D::NUM_GRADIENTS> allFills;
	std::array<T::BorderType, D::NUM_BORDERS> allBorders;
	std::bitset<D::NUM_COLORS> loaded;
	D::StateView<Color, T::FillStyle> state{allColors, loaded, allFills, allBorders};
	D::SetDefaultValues(state, D::ToThemeColor);
	std::u16string name; bool light = false;
	if (!Mac::ReadColorScheme(directory / "Classic.httheme", state, name, light, error))
		return Check(false, "Whole Classic drawing input failed");
	T::BackgroundStyle actual;
	const auto identity = [](Color value) { return value; };
	if (!D::GetFillStyle(std::span<const Color, D::NUM_COLORS>(allColors),
		std::span<const T::FillStyle, D::NUM_GRADIENTS>(allFills), D::GRADIENT_STATUSHIGHLIGHTBACK, &actual.Fill, identity)
		|| !D::GetBorderStyle(std::span<const Color, D::NUM_COLORS>(allColors),
			std::span<const T::BorderType, D::NUM_BORDERS>(allBorders), D::BORDER_STATUSHIGHLIGHT, &actual.Border, identity))
		return Check(false, "Whole Classic style resolution failed");
	std::array<unsigned char, 4 * 4 * 4> reference{};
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
		CGRect rect = CGRectMake(0, 0, 4, 4);
		ok &= Check(Mac::DrawThemeBackgroundPixels(context, &rect, scale, background, 96)
			&& CGRectEqualToRect(rect, CGRectMake(1, 1, 2, 2)), "Loaded fill/gradient/direction/border background failed");
		ok &= Check(pixels[0] == 255 && pixels[1] == 0 && pixels[2] == 0 && pixels[3] == 255
			&& pixels[offset] == 0xdd && pixels[offset + 1] == 0xdd && pixels[offset + 2] == 0xdd,
			"File styles -> background -> physical pixel border/fill differs");
		rect = CGRectMake(0, 0, 4, 4);
		ok &= Check(Mac::DrawThemeBackgroundPixels(context, &rect, scale, actual, 96)
			&& pixels[0] == 0x33 && pixels[1] == 0x84 && pixels[2] == 0xff && pixels[3] == 255,
			"Whole theme -> final style -> actual Classic border pixels differ");
		for (std::size_t y = 0; y < 4; ++y) {
			for (std::size_t x = 0; x < 4 * 4; ++x) {
				const auto pixel = pixels[y * (4 * scale * 4) + x];
				if (scale == 1) reference[y * 16 + x] = pixel;
				else ok &= Check(reference[y * 16 + x] == pixel, "Whole loaded background differs across backing scales");
			}
		}
	}
	return ok;
}
}
int main(int argc, char **argv)
{
	try {
		if (argc != 2) return 2;
		bool ok = InputRules(); ok &= StyleInputs(); ok &= FileColorFallbacks(); ok &= ResolvedFillInputs(); ok &= HeaderInputs(); ok &= WholeSchemeInputs(argv[1]); ok &= SchemeFileBoundary(); ok &= UpstreamThemes(argv[1]); ok &= FileToPixels(argv[1]);
		return ok ? 0 : 1;
	} catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
