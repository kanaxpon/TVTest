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


// Original CColorScheme rows, in their original index order.
	{L"ScreenBorder",                           Theme::BorderType::None,   COLOR_SCREENBORDER},
	{L"WindowFrameBorder",                      Theme::BorderType::None,   COLOR_WINDOWFRAMEBORDER},
	{L"WindowActiveFrameBorder",                Theme::BorderType::None,   COLOR_WINDOWACTIVEFRAMEBORDER},
	{L"StatusBorder",                           Theme::BorderType::Raised, COLOR_STATUSBORDER},
	{L"StatusItemBorder",                       Theme::BorderType::None,   COLOR_STATUSITEMBORDER},
	{L"StatusBottomItemBorder",                 Theme::BorderType::None,   COLOR_STATUSBOTTOMITEMBORDER},
	{L"StatusHighlightBorder",                  Theme::BorderType::None,   COLOR_STATUSHIGHLIGHTBORDER},
	{L"StatusEventProgressBorder",              Theme::BorderType::None,   COLOR_STATUSEVENTPROGRESSBORDER},
	{L"StatusEventProgressElapsedBorder",       Theme::BorderType::None,   COLOR_STATUSEVENTPROGRESSELAPSEDBORDER},
	{L"TitleBarBorder",                         Theme::BorderType::Raised, COLOR_TITLEBARBORDER},
	{L"TitleBarCaptionBorder",                  Theme::BorderType::None,   COLOR_TITLEBARTEXTBORDER},
	{L"TitleBarIconBorder",                     Theme::BorderType::None,   COLOR_TITLEBARICONBORDER},
	{L"TitleBarHighlightBorder",                Theme::BorderType::None,   COLOR_TITLEBARHIGHLIGHTBORDER},
	{L"SideBarBorder",                          Theme::BorderType::Raised, COLOR_SIDEBARBORDER},
	{L"SideBarItemBorder",                      Theme::BorderType::None,   COLOR_SIDEBARITEMBORDER},
	{L"SideBarHighlightBorder",                 Theme::BorderType::None,   COLOR_SIDEBARHIGHLIGHTBORDER},
	{L"SideBarCheckBorder",                     Theme::BorderType::Sunken, COLOR_SIDEBARCHECKBORDER},
	{L"ProgramGuideStatusBorder",               Theme::BorderType::Sunken, COLOR_STATUSBORDER},
	{L"PanelTabBorder",                         Theme::BorderType::Solid,  COLOR_PANELTABBORDER},
	{L"PanelCurTabBorder",                      Theme::BorderType::Solid,  COLOR_PANELCURTABBORDER},
	{L"PanelTabMarginBorder",                   Theme::BorderType::None,   COLOR_PANELTABMARGINBORDER},
	{L"PanelTitleBorder",                       Theme::BorderType::Raised, COLOR_PANELTITLEBORDER},
	{L"InformationPanelEventInfoBorder",        Theme::BorderType::None,   COLOR_INFORMATIONPANEL_EVENTINFOBORDER},
	{L"InformationPanelButtonBorder",           Theme::BorderType::None,   COLOR_INFORMATIONPANEL_BUTTONBORDER},
	{L"InformationPanelHotButtonBorder",        Theme::BorderType::None,   COLOR_INFORMATIONPANEL_HOTBUTTONBORDER},
	{L"ProgramListPanelChannelBorder",          Theme::BorderType::None,   COLOR_PROGRAMLISTPANEL_CHANNELBORDER},
	{L"ProgramListPanelCurChannelBorder",       Theme::BorderType::None,   COLOR_PROGRAMLISTPANEL_CURCHANNELBORDER},
	{L"ProgramListPanelChannelButtonBorder",    Theme::BorderType::None,   COLOR_PROGRAMLISTPANEL_CHANNELBUTTONBORDER},
	{L"ProgramListPanelChannelButtonHotBorder", Theme::BorderType::None,   COLOR_PROGRAMLISTPANEL_CHANNELBUTTONHOTBORDER},
	{L"ProgramListPanelEventBorder",            Theme::BorderType::None,   COLOR_PROGRAMLISTPANEL_EVENTBORDER},
	{L"ProgramListPanelCurEventBorder",         Theme::BorderType::None,   COLOR_PROGRAMLISTPANEL_CUREVENTBORDER},
	{L"ProgramListPanelTitleBorder",            Theme::BorderType::None,   COLOR_PROGRAMLISTPANEL_TITLEBORDER},
	{L"ProgramListPanelCurTitleBorder",         Theme::BorderType::None,   COLOR_PROGRAMLISTPANEL_CURTITLEBORDER},
	{L"ChannelPanelChannelNameBorder",          Theme::BorderType::None,   COLOR_CHANNELPANEL_CHANNELNAMEBORDER},
	{L"ChannelPanelCurChannelNameBorder",       Theme::BorderType::None,   COLOR_CHANNELPANEL_CURCHANNELNAMEBORDER},
	{L"ChannelPanelEventNameBorder",            Theme::BorderType::None,   COLOR_CHANNELPANEL_EVENTNAME1BORDER},
	{L"ChannelPanelEventName2Border",           Theme::BorderType::None,   COLOR_CHANNELPANEL_EVENTNAME2BORDER},
	{L"ChannelPanelCurEventNameBorder",         Theme::BorderType::None,   COLOR_CHANNELPANEL_CUREVENTNAME1BORDER},
	{L"ChannelPanelCurEventName2Border",        Theme::BorderType::None,   COLOR_CHANNELPANEL_CUREVENTNAME2BORDER},
	{L"ChannelPanelFeaturedMarkBorder",         Theme::BorderType::Solid,  COLOR_CHANNELPANEL_FEATUREDMARKBORDER},
	{L"ChannelPanelProgressBorder",             Theme::BorderType::None,   COLOR_CHANNELPANEL_PROGRESSBORDER},
	{L"ChannelPanelCurProgressBorder",          Theme::BorderType::None,   COLOR_CHANNELPANEL_CURPROGRESSBORDER},
	{L"ControlPanelItemBorder",                 Theme::BorderType::None,   COLOR_CONTROLPANELITEMBORDER},
	{L"ControlPanelHighlightBorder",            Theme::BorderType::None,   COLOR_CONTROLPANELHIGHLIGHTBORDER},
	{L"ControlPanelCheckedBorder",              Theme::BorderType::None,   COLOR_CONTROLPANELCHECKEDBORDER},
	{L"ProgramGuideFeaturedMarkBorder",         Theme::BorderType::Solid,  COLOR_PROGRAMGUIDE_FEATUREDMARKBORDER},
	{L"ProgramGuideDateButtonBorder",           Theme::BorderType::Raised, COLOR_PROGRAMGUIDE_DATEBUTTON_BORDER},
	{L"ProgramGuideDateButtonCurBorder",        Theme::BorderType::Sunken, COLOR_PROGRAMGUIDE_DATEBUTTON_CURBORDER},
	{L"ProgramGuideDateButtonHotBorder",        Theme::BorderType::Raised, COLOR_PROGRAMGUIDE_DATEBUTTON_HOTBORDER},
	{L"ProgramGuideTimeButtonBorder",           Theme::BorderType::Raised, -1},
	{L"ProgramGuideTimeButtonCurBorder",        Theme::BorderType::Sunken, -1},
	{L"ProgramGuideTimeButtonHotBorder",        Theme::BorderType::Raised, -1},
	{L"ProgramGuideFavoriteButtonBorder",       Theme::BorderType::Raised, -1},
	{L"ProgramGuideFavoriteButtonCurBorder",    Theme::BorderType::Sunken, -1},
	{L"ProgramGuideFavoriteButtonHotBorder",    Theme::BorderType::Raised, -1},
