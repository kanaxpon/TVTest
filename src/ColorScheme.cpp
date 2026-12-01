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


#include "stdafx.h"
#include <algorithm>
#include "TVTest.h"
#include "AppMain.h"
#include "ColorScheme.h"
#include "Settings.h"
#include "ThemeParsing.h"
#include "ThemeManager.h"
#include "resource.h"
#include "Common/DebugDef.h"


namespace TVTest
{

const CColorScheme::ColorInfo CColorScheme::m_ColorInfoList[NUM_COLORS] = {
#include "ColorSchemeColorInfo.inc"
};

const CColorScheme::GradientInfo CColorScheme::m_GradientInfoList[NUM_GRADIENTS] = {
#include "ColorSchemeGradientInfo.inc"
};

const CColorScheme::BorderInfo CColorScheme::m_BorderInfoList[NUM_BORDERS] = {
#include "ColorSchemeBorderInfo.inc"
};

const Theme::BorderType CColorScheme::m_CustomDefaultBorderList[NUM_BORDERS] = {
#include "ColorSchemeCustomBorders.inc"
};


CColorScheme::CColorScheme()
{
	SetDefault();
}


CColorScheme::CColorScheme(const CColorScheme &ColorScheme)
{
	*this = ColorScheme;
}


COLORREF CColorScheme::GetColor(int Type) const
{
	if (Type < 0 || Type >= NUM_COLORS)
		return CLR_INVALID;
	return m_ColorList[Type];
}


COLORREF CColorScheme::GetColor(LPCTSTR pszText) const
{
	for (int i = 0; i < NUM_COLORS; i++) {
		if (::lstrcmpi(m_ColorInfoList[i].pszText, pszText) == 0)
			return m_ColorList[i];
	}
	return CLR_INVALID;
}


bool CColorScheme::SetColor(int Type, COLORREF Color)
{
	if (Type < 0 || Type >= NUM_COLORS)
		return false;
	m_ColorList[Type] = Color;
	return true;
}


Theme::GradientType CColorScheme::GetGradientType(int Gradient) const
{
	if (Gradient < 0 || Gradient >= NUM_GRADIENTS)
		return Theme::GradientType::Normal;
	return m_FillList[Gradient].Gradient.Type;
}


Theme::GradientType CColorScheme::GetGradientType(LPCTSTR pszText) const
{
	int Length = ::lstrlen(pszText);
	if (Length > 8 && ::lstrcmpi(pszText + (Length - 8), TEXT("Gradient")) == 0) {
		Length -= 8;
		for (int i = 0; i < NUM_GRADIENTS; i++) {
			if (::StrCmpNI(m_GradientInfoList[i].pszText, pszText, Length) == 0
					&& m_GradientInfoList[i].pszText[Length] == _T('\0'))
				return m_FillList[i].Gradient.Type;
		}
	}
	return Theme::GradientType::Normal;
}


bool CColorScheme::SetGradientStyle(int Gradient, const GradientStyle &Style)
{
	if (Gradient < 0 || Gradient >= NUM_GRADIENTS)
		return false;
	m_FillList[Gradient].Gradient.Type = Style.Type;
	m_FillList[Gradient].Gradient.Direction = Style.Direction;
	return true;
}


bool CColorScheme::GetGradientStyle(int Gradient, GradientStyle *pStyle) const
{
	if (Gradient < 0 || Gradient >= NUM_GRADIENTS)
		return false;
	*pStyle = m_FillList[Gradient].Gradient;
	return true;
}


bool CColorScheme::GetGradientStyle(int Gradient, Theme::GradientStyle *pStyle) const
{
	if (Gradient < 0 || Gradient >= NUM_GRADIENTS)
		return false;
	pStyle->Type = m_FillList[Gradient].Gradient.Type;
	pStyle->Direction = m_FillList[Gradient].Gradient.Direction;
	if (m_GradientInfoList[Gradient].Color1 >= 0) {
		pStyle->Color1 = m_ColorList[m_GradientInfoList[Gradient].Color1];
		pStyle->Color2 = m_ColorList[m_GradientInfoList[Gradient].Color2];
	} else {
		pStyle->Color1 = Theme::ThemeColor();
		pStyle->Color2 = Theme::ThemeColor();
	}
	return true;
}


bool CColorScheme::GetFillStyle(int Gradient, Theme::FillStyle *pStyle) const
{
	if (Gradient < 0 || Gradient >= NUM_GRADIENTS)
		return false;
	pStyle->Type = m_FillList[Gradient].Type;
	GetGradientStyle(Gradient, &pStyle->Gradient);
	return true;
}


Theme::BorderType CColorScheme::GetBorderType(int Border) const
{
	if (Border < 0 || Border >= NUM_BORDERS)
		return Theme::BorderType::None;
	return m_BorderList[Border];
}


bool CColorScheme::SetBorderType(int Border, Theme::BorderType Type)
{
	if (Border < 0 || Border >= NUM_BORDERS
			|| Type < Theme::BorderType::None || Type > Theme::BorderType::Raised)
		return false;
	m_BorderList[Border] = Type;
	return true;
}


bool CColorScheme::GetBorderStyle(int Border, Theme::BorderStyle *pStyle) const
{
	if (Border < 0 || Border >= NUM_BORDERS)
		return false;
	pStyle->Type = m_BorderList[Border];
	if (m_BorderInfoList[Border].Color >= 0)
		pStyle->Color = m_ColorList[m_BorderInfoList[Border].Color];
	else
		pStyle->Color = Theme::ThemeColor();
	return true;
}


void CColorScheme::SetName(LPCTSTR pszName)
{
	StringUtility::Assign(m_Name, pszName);
}


bool CColorScheme::Load(CSettings &Settings)
{
	const auto equals = [](std::wstring_view A, std::wstring_view B) {
		// Settings buffer and shared token literals are NUL terminated.
		return ::lstrcmpi(A.data(), B.data()) == 0;
	};
	TCHAR szText[MAX_COLORSCHEME_NAME];

	if (!Settings.SetSection(TEXT("ColorScheme")))
		return false;

	if (Settings.Read(TEXT("Name"), szText, lengthof(szText)))
		SetName(szText);

	TCHAR szBase[8];
	if (Settings.Read(TEXT("Base"), szBase, lengthof(szBase))) {
		if (::lstrcmpi(szBase, TEXT("dark")) == 0)
			m_BaseScheme = BaseSchemeType::Dark;
		else if (::lstrcmpi(szBase, TEXT("light")) == 0)
			m_BaseScheme = BaseSchemeType::Light;
	}

	m_LoadedFlags.reset();
	for (int i = 0; i < NUM_COLORS; i++) {
		if (Settings.ReadColor(m_ColorInfoList[i].pszText, &m_ColorList[i]))
			SetLoadedFlag(i);
	}

	for (int i = 0; i < NUM_GRADIENTS; i++) {
		if (m_GradientInfoList[i].Color1 >= 0
				&& IsLoaded(m_GradientInfoList[i].Color1)
				&& !IsLoaded(m_GradientInfoList[i].Color2)) {
			m_ColorList[m_GradientInfoList[i].Color2] = m_ColorList[m_GradientInfoList[i].Color1];
			SetLoadedFlag(m_GradientInfoList[i].Color2);
			m_FillList[i].Gradient.Type = Theme::GradientType::Normal;
		}
	}

	static const struct {
		int To, From;
	} ColorMap[] = {
		//{COLOR_STATUSBORDER,                          COLOR_STATUSBACK1},
		{COLOR_STATUSBOTTOMITEMBACK1,                 COLOR_STATUSBACK2},
		{COLOR_STATUSBOTTOMITEMBACK2,                 COLOR_STATUSBOTTOMITEMBACK1},
		{COLOR_STATUSBOTTOMITEMTEXT,                  COLOR_STATUSTEXT},
		{COLOR_STATUSBOTTOMITEMBORDER,                COLOR_STATUSBOTTOMITEMBACK1},
		{COLOR_STATUSEVENTPROGRESSBORDER,             COLOR_STATUSEVENTPROGRESSBACK1},
		{COLOR_STATUSEVENTPROGRESSELAPSEDBORDER,      COLOR_STATUSEVENTPROGRESSELAPSED1},
		{COLOR_WINDOWFRAMEBORDER,                     COLOR_WINDOWFRAMEBACK},
		{COLOR_WINDOWACTIVEFRAMEBACK,                 COLOR_WINDOWFRAMEBACK},
		{COLOR_WINDOWACTIVEFRAMEBORDER,               COLOR_WINDOWACTIVEFRAMEBACK},
		{COLOR_INFORMATIONPANEL_EVENTINFOBORDER,      COLOR_PROGRAMINFOBACK},
		{COLOR_INFORMATIONPANEL_BUTTONBACK1,          COLOR_PANELBACK},
		{COLOR_INFORMATIONPANEL_BUTTONBACK2,          COLOR_INFORMATIONPANEL_BUTTONBACK1},
		{COLOR_INFORMATIONPANEL_BUTTONTEXT,           COLOR_PANELTEXT},
		{COLOR_INFORMATIONPANEL_HOTBUTTONBACK1,       COLOR_PANELBACK},
		{COLOR_INFORMATIONPANEL_HOTBUTTONBACK2,       COLOR_INFORMATIONPANEL_HOTBUTTONBACK1},
		{COLOR_INFORMATIONPANEL_HOTBUTTONTEXT,        COLOR_PANELTEXT},
		{COLOR_PROGRAMLISTPANEL_CUREVENTTEXT,         COLOR_PROGRAMLISTPANEL_EVENTTEXT},
		{COLOR_PROGRAMLISTPANEL_CURTITLETEXT,         COLOR_PROGRAMLISTPANEL_TITLETEXT},
		{COLOR_PANELTABLINE,                          COLOR_PANELTABBORDER},
		//{COLOR_PANELTITLEBORDER,                      COLOR_PANELTITLEBACK1},
		{COLOR_CHANNELPANEL_CURCHANNELNAMETEXT,       COLOR_CHANNELPANEL_CHANNELNAMETEXT},
		{COLOR_CHANNELPANEL_EVENTNAME2TEXT,           COLOR_CHANNELPANEL_EVENTNAME1TEXT},
		{COLOR_CHANNELPANEL_EVENTNAME2BORDER,         COLOR_CHANNELPANEL_EVENTNAME1BORDER},
		{COLOR_CHANNELPANEL_CUREVENTNAME1TEXT,        COLOR_CHANNELPANEL_EVENTNAME1TEXT},
		{COLOR_CHANNELPANEL_CUREVENTNAME1BORDER,      COLOR_CHANNELPANEL_EVENTNAME1BORDER},
		{COLOR_CHANNELPANEL_CUREVENTNAME2TEXT,        COLOR_CHANNELPANEL_CUREVENTNAME1TEXT},
		{COLOR_CHANNELPANEL_CUREVENTNAME2BORDER,      COLOR_CHANNELPANEL_CUREVENTNAME1BORDER},
		{COLOR_CHANNELPANEL_PROGRESSBORDER,           COLOR_CHANNELPANEL_PROGRESS1},
		{COLOR_CHANNELPANEL_CURPROGRESSBORDER,        COLOR_CHANNELPANEL_CURPROGRESS1},
		{COLOR_PROGRAMLISTPANEL_CHANNELTEXT,          COLOR_CHANNELPANEL_CHANNELNAMETEXT},
		{COLOR_PROGRAMLISTPANEL_CURCHANNELTEXT,       COLOR_CHANNELPANEL_CURCHANNELNAMETEXT},
		{COLOR_PROGRAMLISTPANEL_CHANNELBUTTONTEXT,    COLOR_PROGRAMLISTPANEL_CHANNELTEXT},
		{COLOR_PROGRAMLISTPANEL_CHANNELBUTTONHOTTEXT, COLOR_PROGRAMLISTPANEL_CURCHANNELTEXT},
		{COLOR_CONTROLPANELBACK1,                     COLOR_PANELBACK},
		{COLOR_CONTROLPANELBACK2,                     COLOR_PANELBACK},
		{COLOR_CONTROLPANELTEXT,                      COLOR_PANELTEXT},
		{COLOR_CONTROLPANELCHECKEDTEXT,               COLOR_CONTROLPANELHIGHLIGHTTEXT},
		{COLOR_CONTROLPANELMARGIN,                    COLOR_PANELBACK},
		{COLOR_CAPTIONPANELBACK,                      COLOR_PROGRAMINFOBACK},
		{COLOR_CAPTIONPANELTEXT,                      COLOR_PROGRAMINFOTEXT},
		{COLOR_TITLEBARTEXT,                          COLOR_STATUSTEXT},
		{COLOR_TITLEBARICON,                          COLOR_TITLEBARTEXT},
		{COLOR_TITLEBARHIGHLIGHTICON,                 COLOR_STATUSHIGHLIGHTTEXT},
		//{COLOR_TITLEBARBORDER,                        COLOR_TITLEBARBACK1},
		{COLOR_SIDEBARICON,                           COLOR_STATUSTEXT},
		{COLOR_SIDEBARHIGHLIGHTICON,                  COLOR_STATUSHIGHLIGHTTEXT},
		{COLOR_SIDEBARCHECKICON,                      COLOR_SIDEBARICON},
		//{COLOR_SIDEBARCHECKBORDER,                    COLOR_SIDEBARCHECKBACK2},
		//{COLOR_SIDEBARBORDER,                         COLOR_SIDEBARBACK1},
		{COLOR_EVENTINFOPOPUP_BACK,                   COLOR_PROGRAMINFOBACK},
		{COLOR_EVENTINFOPOPUP_TEXT,                   COLOR_PROGRAMINFOTEXT},
		{COLOR_EVENTINFOPOPUP_EVENTTITLE,             COLOR_EVENTINFOPOPUP_TEXT},
		{COLOR_PROGRAMGUIDE_CHANNELHIGHLIGHTTEXT,     COLOR_PROGRAMGUIDE_CHANNELTEXT},
		{COLOR_PROGRAMGUIDE_CURCHANNELTEXT,           COLOR_PROGRAMGUIDE_CHANNELTEXT},
		{COLOR_PROGRAMGUIDE_TIMELINE,                 COLOR_PROGRAMGUIDE_TIMETEXT},
		{COLOR_PROGRAMGUIDE_DATEBUTTON_BORDER,        COLOR_PROGRAMGUIDE_DATEBUTTON_BACK1},
		{COLOR_PROGRAMGUIDE_DATEBUTTON_CURTEXT,       COLOR_PROGRAMGUIDE_DATEBUTTON_TEXT},
		{COLOR_PROGRAMGUIDE_DATEBUTTON_CURBACK1,      COLOR_PROGRAMGUIDE_DATEBUTTON_BACK2},
		{COLOR_PROGRAMGUIDE_DATEBUTTON_CURBACK2,      COLOR_PROGRAMGUIDE_DATEBUTTON_BACK1},
		{COLOR_PROGRAMGUIDE_DATEBUTTON_CURBORDER,     COLOR_PROGRAMGUIDE_DATEBUTTON_CURBACK2},
		{COLOR_PROGRAMGUIDE_DATEBUTTON_HOTTEXT,       COLOR_PROGRAMGUIDE_DATEBUTTON_TEXT},
	};

	for (const auto Map : ColorMap) {
		if (!IsLoaded(Map.To) && IsLoaded(Map.From)) {
			m_ColorList[Map.To] = m_ColorList[Map.From];
			SetLoadedFlag(Map.To);
		}
	}

	static const struct {
		int To, From1, From2;
	} MixMap[] = {
		{COLOR_STATUSBORDER,       COLOR_STATUSBACK1,       COLOR_STATUSBACK2},
		{COLOR_PANELTITLEBORDER,   COLOR_PANELTITLEBACK1,   COLOR_PANELTITLEBACK2},
		{COLOR_TITLEBARBORDER,     COLOR_TITLEBARBACK1,     COLOR_TITLEBARBACK2},
		{COLOR_SIDEBARCHECKBORDER, COLOR_SIDEBARCHECKBACK1, COLOR_SIDEBARCHECKBACK2},
		{COLOR_SIDEBARBORDER,      COLOR_SIDEBARBACK1,      COLOR_SIDEBARBACK2},
	};

	for (const auto Map : MixMap) {
		if (!IsLoaded(Map.To) && IsLoaded(Map.From1) && IsLoaded(Map.From2)) {
			m_ColorList[Map.To] = MixColor(m_ColorList[Map.From1], m_ColorList[Map.From2]);
			SetLoadedFlag(Map.To);
		}
	}

	for (int i = 0; i < NUM_GRADIENTS; i++) {
		TCHAR szName[128];

		StringFormat(szName, TEXT("{}Style"), m_GradientInfoList[i].pszText);
		m_FillList[i].Type = Theme::FillType::Gradient;
		if (Settings.Read(szName, szText, lengthof(szText))) {
			if (const auto value = Theme::ParseFillType(std::wstring_view(szText), equals))
				m_FillList[i].Type = *value;
		}

		StringFormat(szName, TEXT("{}Gradient"), m_GradientInfoList[i].pszText);
		m_FillList[i].Gradient.Type = Theme::GradientType::Normal;
		if (Settings.Read(szName, szText, lengthof(szText))) {
			if (const auto value = Theme::ParseGradientType(std::wstring_view(szText), equals))
				m_FillList[i].Gradient.Type = *value;
		} else {
			switch (i) {
			case GRADIENT_TITLEBARICON:
				m_FillList[i].Gradient.Type = m_FillList[GRADIENT_TITLEBARBACK].Gradient.Type;
				break;
			case GRADIENT_SIDEBARCHECKBACK:
				m_FillList[i].Gradient.Type = m_FillList[GRADIENT_SIDEBARBACK].Gradient.Type;
				break;
			}
		}

		StringFormat(szName, TEXT("{}GradientDirection"), m_GradientInfoList[i].pszText);
		m_FillList[i].Gradient.Direction = m_GradientInfoList[i].Direction;
		if (Settings.Read(szName, szText, lengthof(szText))) {
			if (const auto value = Theme::ParseGradientDirection(std::wstring_view(szText), equals))
				m_FillList[i].Gradient.Direction = *value;
		} else {
			switch (i) {
			case GRADIENT_TITLEBARICON:
				m_FillList[i].Gradient.Direction = m_FillList[GRADIENT_TITLEBARBACK].Gradient.Direction;
				break;
			case GRADIENT_SIDEBARCHECKBACK:
				m_FillList[i].Gradient.Direction = m_FillList[GRADIENT_SIDEBARBACK].Gradient.Direction;
				break;
			}
		}
	}

	static const struct {
		int To, From;
	} GradientMap[] = {
		{GRADIENT_CHANNELPANEL_CURCHANNELNAMEBACK,       GRADIENT_CHANNELPANEL_CHANNELNAMEBACK},
		{GRADIENT_CHANNELPANEL_EVENTNAMEBACK2,           GRADIENT_CHANNELPANEL_EVENTNAMEBACK1},
		{GRADIENT_CHANNELPANEL_CUREVENTNAMEBACK1,        GRADIENT_CHANNELPANEL_EVENTNAMEBACK1},
		{GRADIENT_CHANNELPANEL_CUREVENTNAMEBACK2,        GRADIENT_CHANNELPANEL_CUREVENTNAMEBACK1},
		{GRADIENT_CHANNELPANEL_PROGRESS,                 GRADIENT_STATUSEVENTPROGRESSELAPSED},
		{GRADIENT_CHANNELPANEL_CURPROGRESS,              GRADIENT_CHANNELPANEL_PROGRESS},
		{GRADIENT_PROGRAMLISTPANEL_CHANNELBACK,          GRADIENT_CHANNELPANEL_CHANNELNAMEBACK},
		{GRADIENT_PROGRAMLISTPANEL_CURCHANNELBACK,       GRADIENT_CHANNELPANEL_CURCHANNELNAMEBACK},
		{GRADIENT_PROGRAMLISTPANEL_CHANNELBUTTONBACK,    GRADIENT_CHANNELPANEL_CHANNELNAMEBACK},
		//{GRADIENT_PROGRAMLISTPANEL_CHANNELBUTTONHOTBACK, GRADIENT_CHANNELPANEL_CURCHANNELNAMEBACK},
		{GRADIENT_PROGRAMLISTPANEL_CHANNELBUTTONHOTBACK, GRADIENT_CONTROLPANELHIGHLIGHTBACK},
		{GRADIENT_PROGRAMLISTPANEL_CUREVENTBACK,         GRADIENT_PROGRAMLISTPANEL_EVENTBACK},
		{GRADIENT_PROGRAMLISTPANEL_CURTITLEBACK,         GRADIENT_PROGRAMLISTPANEL_TITLEBACK},
		{GRADIENT_CONTROLPANELCHECKEDBACK,               GRADIENT_CONTROLPANELHIGHLIGHTBACK},
		{GRADIENT_TITLEBARBACK,                          GRADIENT_STATUSBACK},
		{GRADIENT_TITLEBARICON,                          GRADIENT_TITLEBARBACK},
		{GRADIENT_TITLEBARHIGHLIGHTBACK,                 GRADIENT_STATUSHIGHLIGHTBACK},
		{GRADIENT_SIDEBARBACK,                           GRADIENT_STATUSBACK},
		{GRADIENT_SIDEBARHIGHLIGHTBACK,                  GRADIENT_STATUSHIGHLIGHTBACK},
		{GRADIENT_SIDEBARCHECKBACK,                      GRADIENT_SIDEBARBACK},
		{GRADIENT_PROGRAMGUIDECURCHANNELBACK,            GRADIENT_PROGRAMGUIDECHANNELBACK},
		{GRADIENT_PROGRAMGUIDE_DATEBUTTON_HOTBACK,       GRADIENT_PROGRAMGUIDE_DATEBUTTON_BACK},
	};

	for (const auto Map : GradientMap) {
		if (m_GradientInfoList[Map.To].Color1 >= 0
				&& !IsLoaded(m_GradientInfoList[Map.To].Color1)
				&& IsLoaded(m_GradientInfoList[Map.From].Color1)) {
			m_ColorList[m_GradientInfoList[Map.To].Color1] = m_ColorList[m_GradientInfoList[Map.From].Color1];
			m_ColorList[m_GradientInfoList[Map.To].Color2] = m_ColorList[m_GradientInfoList[Map.From].Color2];
			SetLoadedFlag(m_GradientInfoList[Map.To].Color1);
			SetLoadedFlag(m_GradientInfoList[Map.To].Color2);
			m_FillList[Map.To] = m_FillList[Map.From];
		}
	}

	bool BorderLoaded[NUM_BORDERS];

	for (int i = 0; i < NUM_BORDERS; i++) {
		m_BorderList[i] = m_BorderInfoList[i].DefaultType;
		BorderLoaded[i] = false;
	}
	if (Settings.SetSection(TEXT("Style"))) {
		for (int i = 0; i < NUM_BORDERS; i++) {
			if (Settings.Read(m_BorderInfoList[i].pszText, szText, lengthof(szText))) {
				if (const auto value = Theme::ParseBorderType(std::wstring_view(szText), equals)) {
					m_BorderList[i] = *value;
					BorderLoaded[i] = true;
				}
			}
		}
	}

	static const struct {
		int To, From;
	} BorderMap[] = {
		{BORDER_PROGRAMLISTPANEL_CHANNEL,          BORDER_CHANNELPANEL_CHANNELNAME},
		{BORDER_PROGRAMLISTPANEL_CURCHANNEL,       BORDER_CHANNELPANEL_CURCHANNELNAME},
		{BORDER_PROGRAMLISTPANEL_CHANNELBUTTONHOT, BORDER_CONTROLPANELHIGHLIGHTITEM},
		{BORDER_SIDEBARITEM,                       BORDER_STATUSITEM},
		{BORDER_SIDEBARHIGHLIGHT,                  BORDER_STATUSHIGHLIGHT},
		{BORDER_PROGRAMGUIDE_DATEBUTTON_HOT,       BORDER_PROGRAMGUIDE_DATEBUTTON},
	};

	for (const auto Map : BorderMap) {
		if (!BorderLoaded[Map.To] && BorderLoaded[Map.From]) {
			m_BorderList[Map.To] = m_BorderList[Map.From];
		}
		const int ColorTo = m_BorderInfoList[Map.To].Color;
		const int ColorFrom = m_BorderInfoList[Map.From].Color;
		if (!IsLoaded(ColorTo) && IsLoaded(ColorFrom)) {
			m_ColorList[ColorTo] = m_ColorList[ColorFrom];
			SetLoadedFlag(ColorTo);
		}
	}

	for (int i = 0; i < NUM_COLORS; i++) {
		if (!IsLoaded(i)
				&& m_ColorInfoList[i].DefaultColor != m_ColorInfoList[i].DefaultLightColor
				&& m_ColorInfoList[i].DefaultLightColor != CLR_INVALID) {
			m_ColorList[i] =
				m_BaseScheme == BaseSchemeType::Dark ?
					m_ColorInfoList[i].DefaultColor :
					m_ColorInfoList[i].DefaultLightColor;
			SetLoadedFlag(i);
		}
	}

	return true;
}


bool CColorScheme::Save(CSettings &Settings, SaveFlag Flags) const
{
	if (!Settings.SetSection(TEXT("ColorScheme")))
		return false;

	bool fSaveAllColors = true, fSaveGradients = true;

	if (!!(Flags & SaveFlag::NoDefault)) {
		/*
			SaveFlag::NoDefault が指定されている場合、デフォルトから変更されていない時のみ設定を保存する。
			Loadの処理が複雑なので、単純に変更されているもののみ保存すればいいという訳ではないため、
			デフォルトから変更されている場合は全ての設定を保存する。
		*/
		CColorScheme DefaultColorScheme;
		int i;

		for (i = 0; i < NUM_COLORS; i++) {
			if ((i < COLOR_PROGRAMGUIDE_CONTENT_FIRST || i > COLOR_PROGRAMGUIDE_CONTENT_LAST)
					&& m_ColorList[i] != DefaultColorScheme.m_ColorList[i])
				break;
		}
		if (i == NUM_COLORS)
			fSaveAllColors = false;

		for (i = 0; i < NUM_GRADIENTS; i++) {
			if (m_FillList[i] != DefaultColorScheme.m_FillList[i])
				break;
		}
		if (i == NUM_GRADIENTS)
			fSaveGradients = false;

		if (!fSaveAllColors || !fSaveGradients)
			Settings.Clear();
	}

	if (!(Flags & SaveFlag::NoName))
		Settings.Write(TEXT("Name"), m_Name);

	Settings.Write(TEXT("Base"), m_BaseScheme == BaseSchemeType::Dark ? TEXT("dark") : TEXT("light"));

	for (int i = 0; i < NUM_COLORS; i++) {
		if (fSaveAllColors || m_ColorList[i] != m_ColorInfoList[i].DefaultColor)
			Settings.WriteColor(m_ColorInfoList[i].pszText, m_ColorList[i]);
	}

	if (fSaveGradients) {
		for (int i = 0; i < NUM_GRADIENTS; i++) {
			TCHAR szName[128];

			StringFormat(szName, TEXT("{}Type"), m_GradientInfoList[i].pszText);
			Settings.Write(szName, Theme::FillTypeNames[static_cast<int>(m_FillList[i].Type)]);
			StringFormat(szName, TEXT("{}Gradient"), m_GradientInfoList[i].pszText);
			Settings.Write(szName, Theme::GradientTypeNames[static_cast<int>(m_FillList[i].Gradient.Type)]);
			StringFormat(szName, TEXT("{}GradientDirection"), m_GradientInfoList[i].pszText);
			Settings.Write(szName, Theme::GradientDirectionNames[static_cast<int>(m_FillList[i].Gradient.Direction)]);
		}
	}

	if (Settings.SetSection(TEXT("Style"))) {
		for (int i = 0; i < NUM_BORDERS; i++)
			Settings.Write(m_BorderInfoList[i].pszText, Theme::BorderTypeNames[static_cast<int>(m_BorderList[i])]);
	}

	return true;
}


bool CColorScheme::Load(LPCTSTR pszFileName)
{
	CSettings Settings;

	if (!Settings.Open(pszFileName, CSettings::OpenFlag::Read))
		return false;

	if (!Load(Settings))
		return false;

	SetFileName(pszFileName);

	if (m_Name.empty()) {
		TCHAR szName[MAX_COLORSCHEME_NAME];
		StringCopy(szName, ::PathFindFileName(pszFileName));
		::PathRemoveExtension(szName);
		SetName(szName);
	}

	return true;
}


bool CColorScheme::Save(LPCTSTR pszFileName, SaveFlag Flags) const
{
	CSettings Settings;

	if (!Settings.Open(pszFileName, CSettings::OpenFlag::Write))
		return false;

	return Save(Settings, Flags);
}


bool CColorScheme::SetFileName(LPCTSTR pszFileName)
{
	StringUtility::Assign(m_FileName, pszFileName);
	return true;
}


void CColorScheme::SetBaseScheme(BaseSchemeType BaseScheme)
{
	m_BaseScheme = BaseScheme;
}


void CColorScheme::SetDefault()
{
	m_BaseScheme = BaseSchemeType::Dark;

	for (int i = 0; i < NUM_COLORS; i++)
		m_ColorList[i] = m_ColorInfoList[i].DefaultColor;

	for (int i = 0; i < NUM_GRADIENTS; i++) {
		m_FillList[i].Type = Theme::FillType::Gradient;
		m_FillList[i].Gradient.Type = Theme::GradientType::Normal;
		m_FillList[i].Gradient.Direction = m_GradientInfoList[i].Direction;
	}

	for (int i = 0; i < NUM_BORDERS; i++)
		m_BorderList[i] = m_CustomDefaultBorderList[i];
}


LPCTSTR CColorScheme::GetColorName(int Type)
{
	if (Type < 0 || Type >= NUM_COLORS)
		return nullptr;
	return m_ColorInfoList[Type].pszName;
}


COLORREF CColorScheme::GetDefaultColor(BaseSchemeType BaseScheme, int Type)
{
	if (Type < 0 || Type >= NUM_COLORS)
		return CLR_INVALID;
	if (BaseScheme == BaseSchemeType::Light
			&& m_ColorInfoList[Type].DefaultLightColor != CLR_INVALID)
		return m_ColorInfoList[Type].DefaultLightColor;
	return m_ColorInfoList[Type].DefaultColor;
}


Theme::GradientType CColorScheme::GetDefaultGradientType(int Gradient)
{
	return Theme::GradientType::Normal;
}


bool CColorScheme::GetDefaultGradientStyle(int Gradient, GradientStyle *pStyle)
{
	if (Gradient < 0 || Gradient >= NUM_GRADIENTS)
		return false;
	pStyle->Type = Theme::GradientType::Normal;
	pStyle->Direction = m_GradientInfoList[Gradient].Direction;
	return true;
}


bool CColorScheme::IsGradientDirectionEnabled(int Gradient)
{
	if (Gradient < 0 || Gradient >= NUM_GRADIENTS)
		return false;
	return m_GradientInfoList[Gradient].fEnableDirection;
}


Theme::BorderType CColorScheme::GetDefaultBorderType(int Border)
{
	if (Border < 0 || Border >= NUM_BORDERS)
		return Theme::BorderType::None;
	return m_BorderInfoList[Border].DefaultType;
}


bool CColorScheme::IsLoaded(int Type) const
{
	if (Type < 0 || Type >= NUM_COLORS)
		return false;
	return m_LoadedFlags[Type];
}


void CColorScheme::SetLoaded()
{
	m_LoadedFlags.set();
}


bool CColorScheme::CompareScheme(const CColorScheme &Scheme) const
{
	for (int i = 0; i < NUM_COLORS; i++) {
		if (Scheme.IsLoaded(i) && m_ColorList[i] != Scheme.m_ColorList[i])
			return false;
	}

	for (int i = 0; i < NUM_GRADIENTS; i++) {
		if (m_FillList[i] != Scheme.m_FillList[i])
			return false;
	}

	for (int i = 0; i < NUM_BORDERS; i++) {
		if (m_BorderList[i] != Scheme.m_BorderList[i])
			return false;
	}

	return true;
}


int CColorScheme::GetColorGradient(int Type)
{
	for (int i = 0; i < NUM_GRADIENTS; i++) {
		if (m_GradientInfoList[i].Color1 == Type
				|| m_GradientInfoList[i].Color2 == Type)
			return i;
	}
	return -1;
}


int CColorScheme::GetColorBorder(int Type)
{
	for (int i = 0; i < NUM_BORDERS; i++) {
		if (m_BorderInfoList[i].Color == Type)
			return i;
	}
	return -1;
}


void CColorScheme::SetLoadedFlag(int Color)
{
	m_LoadedFlags.set(Color);
}




bool CColorSchemeList::Add(CColorScheme *pColorScheme)
{
	if (pColorScheme == nullptr)
		return false;
	m_List.emplace_back(pColorScheme);
	return true;
}


bool CColorSchemeList::Insert(int Index, CColorScheme *pColorScheme)
{
	if (Index < 0)
		return false;
	if (static_cast<size_t>(Index) >= m_List.size())
		return Add(pColorScheme);
	auto i = m_List.begin();
	std::advance(i, Index);
	m_List.emplace(i, pColorScheme);
	return true;
}


bool CColorSchemeList::Load(LPCTSTR pszDirectory)
{
	WIN32_FIND_DATA wfd;
	TCHAR szFileName[MAX_PATH];

	::PathCombine(szFileName, pszDirectory, TEXT("*.httheme"));
	const HANDLE hFind = ::FindFirstFileEx(szFileName, FindExInfoBasic, &wfd, FindExSearchNameMatch, nullptr, 0);
	if (hFind != INVALID_HANDLE_VALUE) {
		do {
			if ((wfd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
				CColorScheme *pColorScheme;

				::PathCombine(szFileName, pszDirectory, wfd.cFileName);
				pColorScheme = new CColorScheme;
				if (pColorScheme->Load(szFileName))
					Add(pColorScheme);
				else
					delete pColorScheme;
			}
		} while (::FindNextFile(hFind, &wfd));
		::FindClose(hFind);
	}
	return true;
}


void CColorSchemeList::Clear()
{
	m_List.clear();
}


CColorScheme *CColorSchemeList::GetColorScheme(int Index)
{
	if (Index < 0 || static_cast<size_t>(Index) >= m_List.size())
		return nullptr;
	return m_List[Index].get();
}


bool CColorSchemeList::SetColorScheme(int Index, const CColorScheme *pColorScheme)
{
	if (Index < 0 || static_cast<size_t>(Index) >= m_List.size() || pColorScheme == nullptr)
		return false;
	*m_List[Index] = *pColorScheme;
	return true;
}


int CColorSchemeList::FindByName(LPCTSTR pszName, int FirstIndex) const
{
	if (pszName == nullptr)
		return -1;

	for (int i = std::max(FirstIndex, 0); i < static_cast<int>(m_List.size()); i++) {
		if (!IsStringEmpty(m_List[i]->GetName())
				&& ::lstrcmpi(m_List[i]->GetName(), pszName) == 0)
			return i;
	}
	return -1;
}


void CColorSchemeList::SortByName()
{
	if (m_List.size() > 1) {
		std::ranges::sort(
			m_List,
			[](const std::unique_ptr<CColorScheme> &ColorScheme1,
			   const std::unique_ptr<CColorScheme> &ColorScheme2) -> bool {
				return ::lstrcmpi(ColorScheme1->GetName(), ColorScheme2->GetName()) < 0;
			});
	}
}


} // namespace TVTest
