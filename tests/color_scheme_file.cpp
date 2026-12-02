// SPDX-License-Identifier: GPL-2.0-or-later
#include "ColorSchemeFile.h"
#include <iostream>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#include <shlwapi.h>
#endif

namespace D = TVTest::ColorSchemeData;
bool Check(bool ok, const char *message) { if (!ok) std::cerr << message << '\n'; return ok; }
template<typename C> std::basic_string<C> Text(const char *s) { std::basic_string<C> t; while (*s) t += C(*s++); return t; }
template<typename C> bool Rules()
{
	using View = std::basic_string_view<C>;
	bool ok = true;
	for (const auto &[input, expected] : std::vector<std::pair<const char *, const char *>>{
		{"Classic.httheme", "Classic"}, {"a.b.httheme", "a.b"}, {"no-extension", "no-extension"},
		{".httheme", ""}, {"a.", "a"}, {"a.b c", "a.b c"}, {"a.b c.d", "a.b c"}, {"a.b ", "a.b "},
		{"a.b\tc", "a"}, {"", ""}}) {
		const auto text = Text<C>(input);
		ok &= Check(D::FileNameFallback(View(text)) == Text<C>(expected), "Filename fallback rule differs");
	}
	const auto longName = std::basic_string<C>(130, C('a')) + Text<C>(".httheme");
	ok &= Check(D::FileNameFallback(View(longName)) == std::basic_string<C>(127, C('a')), "Filename truncated after extension removal");
	auto nul = Text<C>("a.b"); nul += C(0); nul += Text<C>(".c");
	ok &= Check(D::FileNameFallback(View(nul)) == Text<C>("a"), "Filename read past NUL");
	return ok;
}
#ifdef _WIN32
bool NativeComparison()
{
	std::vector<std::wstring> names{L"", L".httheme", L"..", L"a.b c.d", L"a.b\tc", L"a.b ", L"a.b\\c", L"a.b\\c.d",
		L"\u65e5\u672c\u8a9e.httheme", std::wstring(130, L'a') + L".ext", std::wstring(125, L'a') + L".x.more"};
	std::vector<std::wstring> level{L""};
	for (int length = 0; length < 6; ++length) {
		std::vector<std::wstring> next;
		for (const auto &prefix : level) for (wchar_t c : {L'a', L'.', L' ', L'\t'}) next.push_back(prefix + c);
		names.insert(names.end(), next.begin(), next.end()); level = std::move(next);
	}
	bool ok = true;
	for (const auto &name : names) {
		wchar_t buffer[128];
		::lstrcpynW(buffer, name.c_str(), 128);
		::PathRemoveExtensionW(buffer);
		if (D::FileNameFallback(std::wstring_view(name)) != buffer) {
			std::wcerr << L"Native mismatch: [" << name << L"] -> [" << buffer << L"]\n";
			ok = false;
		}
	}
	std::cout << names.size() << " native filename comparisons\n";
	return ok;
}
#endif
int main()
{
	bool ok = Rules<char>() && Rules<wchar_t>() && Rules<char16_t>();
#ifdef _WIN32
	ok &= NativeComparison();
#endif
	return ok ? 0 : 1;
}
