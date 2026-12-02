// SPDX-License-Identifier: GPL-2.0-or-later
// Row rules from StatusView.cpp, Copyright(c) 2008-2020 DBCTRADO.
#ifndef TVTEST_STATUS_LAYOUT_H
#define TVTEST_STATUS_LAYOUT_H
#include <cstdint>
#include <cstddef>
#include <limits>
namespace TVTest::StatusLayout
{
// Items contains only visible, borrowed items. Width/full-row policy and
// setters stay on the existing item objects. Estimation uses no-op setters.
// The caller resets previous break flags/actual widths before applying layout.
template<typename Items, typename BreakSetter, typename WidthSetter>
int CalcRows(const Items &List, int MaxWidth, int Padding, int MaxRows,
	BreakSetter SetBreak, WidthSetter SetFullWidth)
{
	if (List.size() > static_cast<std::size_t>(((std::numeric_limits<int>::max)() - 1) / 2))
		return 1;
	const auto fullWidth = static_cast<std::int64_t>(MaxWidth) - Padding;
	if (fullWidth < (std::numeric_limits<int>::min)() || fullWidth > (std::numeric_limits<int>::max)())
		return 1;
	int rows = 1;
	std::int64_t rowWidth = 0;
	for (std::size_t i = 0; i < List.size(); ++i) {
		const auto *item = List[i];
		if (item->IsFullRow() && (item->IsForceFullRow()
				|| (rows < MaxRows && (i == 0 || i + 1 == List.size() || rows + 1 < MaxRows)))) {
			if (i > 0) SetBreak(i - 1);
			SetFullWidth(i, static_cast<int>(fullWidth));
			SetBreak(i);
			++rows;
			if (i + 1 < List.size() && rows < MaxRows) ++rows;
			rowWidth = 0;
			continue;
		}
		const auto width = static_cast<std::int64_t>(item->GetWidth()) + Padding;
		if (rows < MaxRows && rowWidth > 0 && rowWidth + width > MaxWidth) {
			if (i > 0) SetBreak(i - 1);
			++rows;
			rowWidth = width;
		} else {
			rowWidth += width;
		}
	}
	return rows;
}
}
#endif
