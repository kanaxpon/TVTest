/*
  TVTest
  Copyright(c) 2008-2020 DBCTRADO

  This program is free software; you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation; either version 2 of the License, or
  (at your option) any later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program; if not, write to the Free Software
  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
*/


#ifndef TVTEST_COLOR_SCHEME_H
#define TVTEST_COLOR_SCHEME_H


#include <vector>
#include <memory>
#include <bitset>
#include "Theme.h"
#include "ColorSchemeData.h"
#include "Settings.h"


namespace TVTest
{

	constexpr std::size_t MAX_COLORSCHEME_NAME = 128;


	class CColorScheme
	{
	public:
		enum {
#include "ColorSchemeColors.inc"
		};
		enum {
#include "ColorSchemeGradients.inc"
		};
		enum {
#include "ColorSchemeBorders.inc"
		};

		struct GradientStyle
		{
			Theme::GradientType Type;
			Theme::GradientDirection Direction;

			bool operator==(const GradientStyle &Op) const noexcept = default;
		};

		struct FillStyle
		{
			Theme::FillType Type;
			GradientStyle Gradient;

			bool operator==(const FillStyle &Op) const noexcept = default;
		};

		enum class BaseSchemeType {
			Dark,
			Light,
		};

		enum class SaveFlag : unsigned int {
			None      = 0x0000U,
			NoDefault = 0x0001U, // デフォルトと同じ設定を保存しない
			NoName    = 0x0002U, // 名前を保存しない
			TVTEST_ENUM_FLAGS_TRAILER
		};

		CColorScheme();
		CColorScheme(const CColorScheme &ColorScheme);

		COLORREF GetColor(int Type) const;
		COLORREF GetColor(LPCTSTR pszText) const;
		bool SetColor(int Type, COLORREF Color);
		Theme::GradientType GetGradientType(int Gradient) const;
		Theme::GradientType GetGradientType(LPCTSTR pszText) const;
		bool SetGradientStyle(int Gradient, const GradientStyle &Style);
		bool GetGradientStyle(int Gradient, GradientStyle *pStyle) const;
		bool GetGradientStyle(int Gradient, Theme::GradientStyle *pStyle) const;
		bool GetFillStyle(int Gradient, Theme::FillStyle *pStyle) const;
		Theme::BorderType GetBorderType(int Border) const;
		bool SetBorderType(int Border, Theme::BorderType Type);
		bool GetBorderStyle(int Border, Theme::BorderStyle *pStyle) const;
		LPCTSTR GetName() const { return m_Name.c_str(); }
		void SetName(LPCTSTR pszName);
		LPCTSTR GetFileName() const { return m_FileName.c_str(); }
		bool IsLoadedFromFile() const { return !m_FileName.empty(); }
		bool Load(CSettings &Settings);
		bool Save(CSettings &Settings, SaveFlag Flags = SaveFlag::None) const;
		bool Load(LPCTSTR pszFileName);
		bool Save(LPCTSTR pszFileName, SaveFlag Flags = SaveFlag::None) const;
		bool SetFileName(LPCTSTR pszFileName);
		void SetBaseScheme(BaseSchemeType BaseScheme);
		BaseSchemeType GetBaseScheme() const { return m_BaseScheme; }
		void SetDefault();
		bool IsLoaded(int Type) const;
		void SetLoaded();
		bool CompareScheme(const CColorScheme &Scheme) const;

		static LPCTSTR GetColorName(int Type);
		static COLORREF GetDefaultColor(BaseSchemeType BaseScheme, int Type);
		static Theme::GradientType GetDefaultGradientType(int Gradient);
		static bool GetDefaultGradientStyle(int Gradient, GradientStyle *pStyle);
		static bool IsGradientDirectionEnabled(int Gradient);
		static Theme::BorderType GetDefaultBorderType(int Border);
		static int GetColorGradient(int Type);
		static int GetColorBorder(int Type);

	private:
		BaseSchemeType m_BaseScheme;
		COLORREF m_ColorList[NUM_COLORS];
		FillStyle m_FillList[NUM_GRADIENTS];
		Theme::BorderType m_BorderList[NUM_BORDERS];
		String m_Name;
		String m_FileName;
		using ColorInfo = ColorSchemeData::BasicColorInfo<COLORREF>;
		using GradientInfo = ColorSchemeData::GradientInfo;
		using BorderInfo = ColorSchemeData::BorderInfo;

		std::bitset<NUM_COLORS> m_LoadedFlags;
		void SetLoadedFlag(int Color);
		static const ColorInfo m_ColorInfoList[NUM_COLORS];
		static const GradientInfo m_GradientInfoList[NUM_GRADIENTS];
		static const BorderInfo m_BorderInfoList[NUM_BORDERS];
		static const Theme::BorderType m_CustomDefaultBorderList[NUM_BORDERS];
	};

	class CColorSchemeList
	{
	public:
		int NumColorSchemes() const { return static_cast<int>(m_List.size()); }
		bool Add(CColorScheme *pColorScheme);
		bool Insert(int Index, CColorScheme *pColorScheme);
		bool Load(LPCTSTR pszDirectory);
		void Clear();
		CColorScheme *GetColorScheme(int Index);
		bool SetColorScheme(int Index, const CColorScheme *pColorScheme);
		int FindByName(LPCTSTR pszName, int FirstIndex = 0) const;
		void SortByName();

	private:
		std::vector<std::unique_ptr<CColorScheme>> m_List;
	};

} // namespace TVTest


#endif
