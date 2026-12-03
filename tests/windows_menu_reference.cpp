// SPDX-License-Identifier: GPL-2.0-or-later
// Read stock TVTest resources; never execute the module or load its plugins.
#define NOMINMAX
#include <windows.h>
#include "resource.h"
#include "MenuData.h"
#include <fstream>
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>
namespace {
struct Item {
	UINT ID, Type, State;
	bool Submenu;
	std::string Text;
	std::vector<Item> Children;
};
std::string UTF8(std::wstring_view text)
{
	if (text.empty()) return {};
	const int size = WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,text.data(),static_cast<int>(text.size()),nullptr,0,nullptr,nullptr);
	if (size <= 0) throw std::runtime_error("Invalid menu UTF-16");
	std::string result(size,0);
	if (WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,text.data(),static_cast<int>(text.size()),result.data(),size,nullptr,nullptr) != size)
		throw std::runtime_error("Menu UTF-8 conversion failed");
	return result;
}
std::vector<Item> ReadMenu(HMENU menu, unsigned depth, std::size_t &total)
{
	const int count = GetMenuItemCount(menu);
	if (count < 0 || count > 4096 || depth > 32) throw std::runtime_error("Invalid menu bounds");
	std::vector<Item> items;
	for (int i = 0; i < count; ++i) {
		if (++total > 4096) throw std::runtime_error("Excessive menu item count");
		MENUITEMINFOW info{};
		info.cbSize = sizeof(info);
		info.fMask = MIIM_ID | MIIM_FTYPE | MIIM_STATE | MIIM_SUBMENU | MIIM_STRING;
		if (!GetMenuItemInfoW(menu,static_cast<UINT>(i),TRUE,&info) || info.cch > 1024)
			throw std::runtime_error("Cannot query stock menu item");
		std::vector<wchar_t> text(info.cch + 1);
		info.dwTypeData = text.data();
		info.cch = static_cast<UINT>(text.size());
		if (!GetMenuItemInfoW(menu,static_cast<UINT>(i),TRUE,&info) || info.cch >= text.size())
			throw std::runtime_error("Cannot read stock menu item");
		Item item{info.hSubMenu ? 0U : info.wID,info.fType,info.fState,info.hSubMenu != nullptr,UTF8({text.data(),info.cch}),{}};
		if (info.hSubMenu) item.Children = ReadMenu(info.hSubMenu,depth+1,total);
		items.push_back(std::move(item));
	}
	return items;
}
void String(std::ostream &out, std::string_view text)
{
	out << '"';
	constexpr char hex[] = "0123456789abcdef";
	for (const unsigned char ch : text) {
		if (ch == '"' || ch == '\\') out << '\\' << ch;
		else if (ch < 0x20) out << "\\u00" << hex[ch >> 4] << hex[ch & 15];
		else out << ch;
	}
	out << '"';
}
void WriteItems(std::ostream &out, const std::vector<Item> &items)
{
	out << '[';
	bool first = true;
	for (const auto &item : items) {
		if (!first) out << ',';
		first = false;
		out << "{\"id\":";
		if (item.Submenu) out << "null";
		else out << item.ID;
		out << ",\"type\":" << item.Type << ",\"state\":" << item.State
			<< ",\"submenu\":" << (item.Submenu ? "true" : "false") << ",\"text\":";
		String(out,item.Text);
		out << ",\"children\":";
		WriteItems(out,item.Children);
		out << '}';
	}
	out << ']';
}
bool Contains(const std::vector<Item> &items, UINT id)
{
	for (const auto &item : items)
		if ((!item.Submenu && item.ID == id) || Contains(item.Children,id)) return true;
	return false;
}
}
int wmain(int argc, wchar_t **argv)
{
	if (argc != 3) { std::cerr << "Usage: windows-menu-reference TVTest.exe output.json\n"; return 2; }
	try {
		using Module = std::unique_ptr<std::remove_pointer_t<HMODULE>,decltype(&FreeLibrary)>;
		using Menu = std::unique_ptr<std::remove_pointer_t<HMENU>,decltype(&DestroyMenu)>;
		auto modulePath = std::filesystem::absolute(std::filesystem::path(argv[1]));
		modulePath.make_preferred();
		Module module(LoadLibraryExW(modulePath.c_str(),nullptr,LOAD_LIBRARY_AS_DATAFILE_EXCLUSIVE | LOAD_LIBRARY_AS_IMAGE_RESOURCE),FreeLibrary);
		if (!module) throw std::runtime_error("Cannot load TVTest resource data");
		Menu menu(LoadMenuW(module.get(),MAKEINTRESOURCEW(IDM_MENU)),DestroyMenu);
		if (!menu) throw std::runtime_error("Cannot load IDM_MENU");
		std::size_t total = 0;
		const auto items = ReadMenu(menu.get(),0,total);
		using namespace TVTest::MenuData;
		if (items.size() != 1 || !items[0].Submenu || items[0].Children.size() != std::size(DefaultItems))
			throw std::runtime_error("Stock root menu/default table size differs");
		for (std::size_t i = 0; i < std::size(DefaultItems); ++i) {
			const auto &entry = DefaultItems[i];
			const auto &node = items[0].Children[i];
			if (entry.ID == Separator) {
				if (node.Submenu || !(node.Type & MFT_SEPARATOR)) throw std::runtime_error("Stock separator position differs");
			} else if (entry.ID < CM_COMMAND_FIRST) {
				if (!node.Submenu || entry.ID != static_cast<int>(i)) throw std::runtime_error("Stock popup position differs");
			} else if (node.Submenu || node.ID != static_cast<UINT>(entry.Command))
				throw std::runtime_error("Stock root command differs");
		}
		for (UINT id : {CM_ZOOM_100,CM_FULLSCREEN,CM_CLOSE})
			if (!Contains(items,id)) throw std::runtime_error("Required stock command missing");
		std::ofstream out{std::filesystem::path(argv[2]),std::ios::binary};
		out << "{\"schema\":2,\"resourceId\":" << IDM_MENU << ",\"itemCount\":" << total << ",\"items\":";
		WriteItems(out,items);
		out << "}\n";
		out.close();
		if (!out) throw std::runtime_error("Cannot write menu reference");
		std::cout << "Stock menu validated: " << total << " items\n";
		return 0;
	} catch (const std::exception &error) {
		std::cerr << error.what() << '\n';
		return 1;
	}
}
