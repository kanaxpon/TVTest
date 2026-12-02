// SPDX-License-Identifier: GPL-2.0-or-later
#include "StatusLayout.h"
#include <vector>
#include <iostream>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif
struct Item {
	int Width, Actual;
	bool Full, Force, Break = false;
	bool Variable = false, Visible = true;
	bool IsFullRow() const { return Full; }
	bool IsForceFullRow() const { return Force; }
	int GetWidth() const { return Width; }
	int GetActualWidth() const { return Actual; }
	bool IsVariableWidth() const { return Variable; }
	bool GetVisible() const { return Visible; }
};
struct Point { int x, y; };
struct Rect { int left, top, right, bottom; bool operator==(const Rect &) const = default; };
// Original mutating loop, used as a compatibility oracle on safe int inputs.
int Original(std::vector<Item> &items, int maxWidth, int padding, int maxRows)
{
	int rows = 1, rowWidth = 0;
	for (std::size_t i = 0; i < items.size(); ++i) {
		auto &item = items[i];
		if (item.Full && (item.Force || (rows < maxRows && (i == 0 || i + 1 == items.size() || rows + 1 < maxRows)))) {
			if (i > 0) items[i - 1].Break = true;
			item.Actual = maxWidth - padding;
			item.Break = true;
			++rows;
			if (i + 1 < items.size() && rows < maxRows) ++rows;
			rowWidth = 0;
			continue;
		}
		int width = item.Width + padding;
		if (rows < maxRows && rowWidth > 0 && rowWidth + width > maxWidth) {
			if (i > 0) items[i - 1].Break = true;
			++rows; rowWidth = width;
		} else rowWidth += width;
	}
	return rows;
}
int main()
{
	bool ok = true;
	for (int mask = 0; mask < 256; ++mask)
		for (int maxWidth : {-5, 0, 8, 20, 50, 200})
			for (int padding : {-2, 0, 4})
				for (int maxRows : {1, 2, 3, 4}) {
					std::vector<Item> items;
					for (int i = 0; i < 4; ++i)
						items.push_back({8 + i * 5, 8 + i * 5, (mask & (1 << (2*i))) != 0, (mask & (2 << (2*i))) != 0});
					auto original = items;
					const int expected = Original(original, maxWidth, padding, maxRows);
					std::vector<Item*> pointers;
					for (auto &item : items) pointers.push_back(&item);
					const auto estimate = TVTest::StatusLayout::CalcRows(pointers, maxWidth, padding, maxRows, [](auto){}, [](auto,auto){});
					const auto actual = TVTest::StatusLayout::CalcRows(pointers, maxWidth, padding, maxRows,
						[&](auto i){ items[i].Break = true; }, [&](auto i, int width){ items[i].Actual = width; });
					ok &= estimate == expected && actual == expected;
					for (std::size_t i = 0; i < items.size(); ++i)
						ok &= items[i].Actual == original[i].Actual && items[i].Break == original[i].Break;
				}
	std::vector<Item*> empty;
	ok &= TVTest::StatusLayout::CalcRows(empty, 0, 0, 1, [](auto){}, [](auto,auto){}) == 1;
	std::vector<Item> items{{10,10,false,false,false,true}, {20,20,false,false,false,true},
		{30,30,false,false,true,false}, {15,15,false,false,false,true}};
	std::vector<Item*> ptrs;
	for (auto &item : items) ptrs.push_back(&item);
	const auto isBreak = [&](auto i) { return items[i].Break; };
	TVTest::StatusLayout::ExpandVariableItems(ptrs, 100, 2, isBreak, [&](auto i, int width) { items[i].Actual = width; });
	ok &= items[0].Actual == 10 && items[1].Actual == 54 && items[3].Actual == 98;
	const Rect area{3,5,103,45};
	ok &= TVTest::StatusLayout::GetItemRect(ptrs, 1, area, 2, 20, 2, isBreak) == Rect{15,5,71,25};
	ok &= TVTest::StatusLayout::GetItemRect(ptrs, 3, area, 2, 20, 2, isBreak) == Rect{3,25,103,45};
	items[1].Visible = false;
	ok &= TVTest::StatusLayout::GetItemRect(ptrs, 1, area, 2, 20, 2, isBreak) == Rect{15,5,15,25};
	ok &= !TVTest::StatusLayout::GetItemRect(ptrs, 4, area, 2, 20, 2, isBreak);
	const int high = (std::numeric_limits<int>::max)();
	const int low = (std::numeric_limits<int>::min)();
	ok &= !TVTest::StatusLayout::GetItemRect(ptrs, 0, Rect{high-5,0,high,20}, 1, 20, 2, isBreak);
	ok &= !TVTest::StatusLayout::GetItemRect(ptrs, 0, Rect{0,high-5,100,high}, 2, 20, 2, isBreak);
	ok &= !TVTest::StatusLayout::GetItemRect(ptrs, 0, Rect{0,low+5,100,0}, 2, -20, 2, isBreak);
	ok &= TVTest::StatusLayout::GetItemRect(ptrs, 0, Rect{high-12,0,high,20}, 1, 20, 2, isBreak)
		== Rect{high-12,0,high,20};
	const auto getRect = [&](std::size_t i) {
		return TVTest::StatusLayout::GetItemRect(ptrs, i, area, 2, 20, 2, isBreak);
	};
	ok &= TVTest::StatusLayout::HitTest(ptrs, Point{3,5}, getRect) == 0;
	ok &= TVTest::StatusLayout::HitTest(ptrs, Point{14,24}, getRect) == 0;
	ok &= TVTest::StatusLayout::HitTest(ptrs, Point{15,5}, getRect) == 2; // hidden item skipped
	ok &= TVTest::StatusLayout::HitTest(ptrs, Point{3,25}, getRect) == 3;
	ok &= !TVTest::StatusLayout::HitTest(ptrs, Point{103,25}, getRect);
	ok &= !TVTest::StatusLayout::HitTest(ptrs, Point{3,45}, getRect);
	ok &= !TVTest::StatusLayout::HitTest(ptrs, Point{2,5}, getRect);
	// Failed geometry is never read; overlapping items preserve first-hit order.
	ok &= !TVTest::StatusLayout::HitTest(ptrs, Point{0,0}, [](auto) { return std::optional<Rect>(); });
	ok &= TVTest::StatusLayout::HitTest(ptrs, Point{5,5}, [](auto) { return std::optional<Rect>(Rect{0,0,10,10}); }) == 0;
	ok &= !TVTest::StatusLayout::HitTest(ptrs, Point{5,5}, [](auto) { return std::optional<Rect>(Rect{10,10,0,0}); });
#ifdef _WIN32
	for (int y = -2; y <= 50; ++y) for (int x = -2; x <= 110; ++x) {
		std::optional<std::size_t> expected;
		for (std::size_t i = 0; i < ptrs.size(); ++i) {
			if (!ptrs[i]->GetVisible()) continue;
			const auto rect = getRect(i);
			if (!rect) continue;
			const RECT native{rect->left, rect->top, rect->right, rect->bottom};
			if (PtInRect(&native, POINT{x,y})) { expected = i; break; }
		}
		ok &= TVTest::StatusLayout::HitTest(ptrs, Point{x,y}, getRect) == expected;
	}
#endif
	if (!ok) std::cerr << "Status row compatibility differs\n";
	return ok ? 0 : 1;
}
