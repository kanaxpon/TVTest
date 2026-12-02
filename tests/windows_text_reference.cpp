// SPDX-License-Identifier: GPL-2.0-or-later
// Record native GDI behavior; no installed font or font metrics are assumed.
#define NOMINMAX
#include <windows.h>
#include <shlwapi.h>
#include "text_reference_samples.h"
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace {
struct FontContext
{
	HDC DC = CreateCompatibleDC(nullptr);
	HFONT Font = nullptr;
	HGDIOBJ Previous = nullptr;
	~FontContext()
	{
		if (Previous && Previous != HGDI_ERROR) SelectObject(DC, Previous);
		if (Font) DeleteObject(Font);
		if (DC) DeleteDC(DC);
	}
	FontContext() = default;
	FontContext(const FontContext &) = delete;
	FontContext &operator=(const FontContext &) = delete;
	bool Initialize()
	{
		if (!DC) return false;
		Font = CreateFontW(-18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
			OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH, L"Arial");
		if (!Font) return false;
		Previous = SelectObject(DC, Font);
		return Previous && Previous != HGDI_ERROR;
	}
};

std::string Hex(std::wstring_view text)
{
	std::ostringstream output;
	output << std::hex << std::setfill('0');
	for (const auto ch : text)
		output << std::setw(4) << static_cast<unsigned>(ch);
	return output.str();
}
}

int main(int argc, char **argv)
{
	if (argc != 2) return 2;
	// CSettings::Read(int) truncates to 15 code units, rejects only empty
	// input, then calls StrToInt. Capture that native conversion separately.
	std::ofstream integers(std::string(argv[1]) + ".integers.tsv");
	integers << "input_utf16\tpresent\tvalue\n";
	for (const std::wstring_view sample : {L"", L" ", L"12", L"+12", L"-12", L"12tail", L"1.5",
		L"\t-12tail", L"0x10", L"-0x10", L"--1", L"+", L"-", L"2147483647", L"2147483648",
		L"-2147483648", L"-2147483649", L"4294967296", L"999999999999999", L"1234567890123456789",
		L"\u300012", L"\uff11\uff12"}) {
		const std::wstring input(sample.substr(0, 15));
		integers << Hex(sample) << '\t' << !input.empty() << '\t' << StrToIntW(input.c_str()) << '\n';
	}
	integers.flush();
	if (!integers) return 1;
	FontContext context;
	if (!context.Initialize()) return 1;
	TEXTMETRICW metric{};
	wchar_t face[LF_FACESIZE]{};
	if (!GetTextMetricsW(context.DC, &metric) || !GetTextFaceW(context.DC, LF_FACESIZE, face)) return 1;
	std::ofstream output(argv[1]);
	if (!output) return 1;
	output << "# requested=Arial; lfHeight=-18; actual-face-utf16=" << Hex(face)
		<< "; dpi=" << GetDeviceCaps(context.DC, LOGPIXELSY) << '\n';
	output << "case\twidth\theight\textent\ttmHeight\tascent\tdescent\tinternalLeading\tinput_utf16\tmodified_utf16\n";
	int cases = 0;
	for (const auto text : TextReferenceSamples) {
		const std::wstring sample(text.begin(), text.end());
		SIZE extent{};
		if (!GetTextExtentPoint32W(context.DC, sample.data(), static_cast<int>(sample.size()), &extent)) return 1;
		for (const int width : TextReferenceWidths) {
			// DT_MODIFYSTRING can append four characters; retain a guard beyond them.
			std::vector<wchar_t> buffer(sample.size() + 6, 0);
			std::copy(sample.begin(), sample.end(), buffer.begin());
			buffer.back() = 0xffff;
			RECT rect{0, 0, width, 36};
			const int height = DrawTextW(context.DC, buffer.data(), -1, &rect,
				DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS | DT_MODIFYSTRING);
			const auto end = std::find(buffer.begin(), buffer.end() - 1, L'\0');
			if (height <= 0 || buffer.back() != 0xffff || end == buffer.end() - 1) return 1;
			const std::wstring_view modified(buffer.data(), static_cast<std::size_t>(end - buffer.begin()));
			if (width >= extent.cx && modified != sample) return 1;
			output << cases++ << '\t' << width << '\t' << height << '\t' << extent.cx << '\t'
				<< metric.tmHeight << '\t' << metric.tmAscent << '\t' << metric.tmDescent << '\t'
				<< metric.tmInternalLeading << '\t' << Hex(sample) << '\t' << Hex(modified) << '\n';
		}
	}
	output.flush();
	if (!output || cases != 36) return 1;
	std::cout << "Recorded " << cases << " native GDI text cases\n";
	return 0;
}
