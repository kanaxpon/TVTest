// SPDX-License-Identifier: GPL-2.0-or-later
// Row rules from StatusView.cpp, Copyright(c) 2008-2020 DBCTRADO.
#ifndef TVTEST_STATUS_LAYOUT_H
#define TVTEST_STATUS_LAYOUT_H
#include <cstdint>
#include <cstddef>
#include <limits>
#include <optional>
#include <initializer_list>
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
// Expand only the last variable item in each row, exactly as CalcLayout.
// Existing SetActualWidth owns rejection/clamping/OnSizeChanged behavior.
template<typename Items, typename BreakGetter, typename WidthSetter>
void ExpandVariableItems(const Items &List, int MaxWidth, int Padding, BreakGetter IsBreak, WidthSetter SetWidth)
{
	if (List.size() > static_cast<std::size_t>(((std::numeric_limits<int>::max)() - 1) / 2))
		return;
	std::size_t variable = List.size();
	std::int64_t rowWidth = 0;
	for (std::size_t i = 0; i < List.size(); ++i) {
		if (List[i]->IsVariableWidth()) variable = i;
		rowWidth += static_cast<std::int64_t>(List[i]->GetActualWidth()) + Padding;
		if (IsBreak(i) || i + 1 == List.size()) {
			if (variable != List.size()) {
				const auto add = static_cast<std::int64_t>(MaxWidth) - rowWidth;
				const auto width = static_cast<std::int64_t>(List[variable]->GetActualWidth()) + add;
				if (add > 0 && width >= (std::numeric_limits<int>::min)() && width <= (std::numeric_limits<int>::max)())
					SetWidth(variable, static_cast<int>(width));
			}
			variable = List.size();
			rowWidth = 0;
		}
	}
}

// Rect has original RECT-style left/top/right/bottom members; preserve
// hidden items' zero width, row breaks before visibility, and unclipped extents.
// Caller supplies the DPI-resolved client interior. Overflow returns no rect.
template<typename Items, typename Rect, typename BreakGetter>
std::optional<Rect> GetItemRect(const Items &List, std::size_t Index, Rect Area,
	int Rows, int ItemHeight, int Padding, BreakGetter IsBreak)
{
	if (Index >= List.size() || List.size() > static_cast<std::size_t>(((std::numeric_limits<int>::max)() - 1) / 2))
		return std::nullopt;
	const std::int64_t origin = Area.left;
	std::int64_t left = Area.left, top = Area.top;
	std::int64_t bottom = Rows > 1 ? top + ItemHeight : Area.bottom;
	for (std::size_t i = 0; i < Index; ++i) {
		if (IsBreak(i)) {
			left = origin;
			top = bottom;
			bottom += ItemHeight;
		} else if (List[i]->GetVisible()) {
			left += static_cast<std::int64_t>(List[i]->GetActualWidth()) + Padding;
		}
	}
	const auto right = left + (List[Index]->GetVisible() ? static_cast<std::int64_t>(List[Index]->GetActualWidth()) + Padding : 0);
	for (auto value : {left, top, right, bottom}) {
		if (value < (std::numeric_limits<int>::min)() || value > (std::numeric_limits<int>::max)())
			return std::nullopt;
	}
	Area.left = static_cast<int>(left); Area.top = static_cast<int>(top);
	Area.right = static_cast<int>(right); Area.bottom = static_cast<int>(bottom);
	return Area;
}

// Original WM_MOUSEMOVE hit order: first visible item, left/top inclusive,
// right/bottom exclusive. Failed or empty/inverted rectangles never hit.
// GetRect returns the same optional RECT-compatible geometry used for drawing.
template<typename Items, typename Point, typename RectGetter>
std::optional<std::size_t> HitTest(const Items &List, Point Position, RectGetter GetRect)
{
	if (List.size() > static_cast<std::size_t>((std::numeric_limits<int>::max)()))
		return std::nullopt;
	for (std::size_t i = 0; i < List.size(); ++i) {
		if (!List[i]->GetVisible())
			continue;
		const auto rect = GetRect(i);
		if (rect && Position.x >= rect->left && Position.x < rect->right
				&& Position.y >= rect->top && Position.y < rect->bottom)
			return i;
	}
	return std::nullopt;
}

}
#endif
