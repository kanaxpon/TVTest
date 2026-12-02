// SPDX-License-Identifier: GPL-2.0-or-later
#ifndef TVTEST_TEXT_REFERENCE_SAMPLES_H
#define TVTEST_TEXT_REFERENCE_SAMPLES_H
#include <string_view>
inline constexpr std::u16string_view TextReferenceSamples[] = {
	u"ABCDEFGHIJKLMNO", u"alpha beta gamma", u"TVTest & &&",
	u"\u65e5\u672c\u8a9e\u306e\u756a\u7d44\u540d",
};
inline constexpr int TextReferenceWidths[] = {1, 5, 10, 20, 40, 80, 120, 180, 512};
#endif
