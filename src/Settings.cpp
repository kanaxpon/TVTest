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
#include "TVTest.h"
#include "Settings.h"
#include "SettingsParsing.h"
#include "FontSettingsParsing.h"
#include <algorithm>
#include <utility>
#include "Common/DebugDef.h"


namespace TVTest
{


static unsigned int StrToUInt(LPCTSTR pszValue)
{
	return static_cast<unsigned int>(std::_tcstoul(pszValue, nullptr, 0));
}


CSettings::~CSettings()
{
	Close();
}


bool CSettings::Open(LPCTSTR pszFileName, OpenFlag Flags)
{
	Close();

	if (IsStringEmpty(pszFileName) || ::lstrlen(pszFileName) >= MAX_PATH
			|| !(Flags & (OpenFlag::Read | OpenFlag::Write))
			|| (Flags & (OpenFlag::Write | OpenFlag::WriteVolatile)) == (OpenFlag::Write | OpenFlag::WriteVolatile))
		return false;

	CIniFile::OpenFlag IniFlags = CIniFile::OpenFlag::None;
	if (!!(Flags & OpenFlag::Read))
		IniFlags |= CIniFile::OpenFlag::Read;
	if (!!(Flags & OpenFlag::Write))
		IniFlags |= CIniFile::OpenFlag::Write;
	if (!!(Flags & OpenFlag::WriteVolatile))
		IniFlags |= CIniFile::OpenFlag::WriteVolatile;
	if (!m_IniFile.Open(pszFileName, IniFlags))
		return false;

	m_OpenFlags = Flags;
	if (!!(Flags & OpenFlag::WriteVolatile))
		m_OpenFlags |= OpenFlag::Write;

	return true;
}


void CSettings::Close()
{
	m_IniFile.Close();
	m_OpenFlags = OpenFlag::None;
}


bool CSettings::IsOpened() const
{
	return !!m_OpenFlags;
}


bool CSettings::Clear()
{
	if (!(m_OpenFlags & OpenFlag::Write))
		return false;

	return m_IniFile.ClearSection();
}


bool CSettings::SetSection(LPCTSTR pszSection)
{
	if (!m_OpenFlags)
		return false;

	return m_IniFile.SelectSection(pszSection);
}


bool CSettings::IsSectionExists(LPCTSTR pszSection)
{
	return m_IniFile.IsSectionExists(pszSection);
}


bool CSettings::GetEntries(EntryList *pEntries)
{
	return m_IniFile.GetEntries(pEntries);
}


bool CSettings::IsValueExists(LPCTSTR pszValueName)
{
	return m_IniFile.IsValueExists(pszValueName);
}


bool CSettings::DeleteValue(LPCTSTR pszValueName)
{
	if (!(m_OpenFlags & OpenFlag::Write))
		return false;

	return m_IniFile.DeleteValue(pszValueName);
}


bool CSettings::Read(LPCTSTR pszValueName, int *pData)
{
	TCHAR szValue[16];

	if (!Read(pszValueName, szValue, lengthof(szValue)) || szValue[0] == _T('\0'))
		return false;
	*pData = ::StrToInt(szValue);
	return true;
}


bool CSettings::Write(LPCTSTR pszValueName, int Data)
{
	TCHAR szValue[16];

	StringFormat(szValue, TEXT("{}"), Data);
	return Write(pszValueName, szValue);
}


bool CSettings::Read(LPCTSTR pszValueName, unsigned int *pData)
{
	TCHAR szValue[16];

	if (!Read(pszValueName, szValue, 16) || szValue[0] == _T('\0'))
		return false;
	*pData = StrToUInt(szValue);
	return true;
}


bool CSettings::Write(LPCTSTR pszValueName, unsigned int Data)
{
	TCHAR szValue[16];

	StringFormat(szValue, TEXT("{}"), Data);
	return Write(pszValueName, szValue);
}


bool CSettings::Read(LPCTSTR pszValueName, LPTSTR pszData, unsigned int Max)
{
	if (!(m_OpenFlags & OpenFlag::Read))
		return false;

	if (pszData == nullptr)
		return false;

	String Value;
	if (!m_IniFile.GetValue(pszValueName, &Value))
		return false;

	StringCopy(pszData, Value.c_str(), Max);

	return true;
}


bool CSettings::Write(LPCTSTR pszValueName, LPCTSTR pszData)
{
	if (!(m_OpenFlags & OpenFlag::Write))
		return false;

	if (pszData == nullptr)
		return false;

	// 文字列が ' か " で囲まれていると読み込み時に除去されてしまうので、
	// 余分に " で囲っておく。
	if (pszData[0] == _T('"') || pszData[0] == _T('\'')) {
		String Buff;
		Buff = TEXT("\"");
		Buff += pszData;
		Buff += TEXT("\"");
		return m_IniFile.SetValue(pszValueName, Buff.c_str());
	}

	return m_IniFile.SetValue(pszValueName, pszData);
}


bool CSettings::Read(LPCTSTR pszValueName, String *pValue)
{
	if (!(m_OpenFlags & OpenFlag::Read))
		return false;

	if (pValue == nullptr)
		return false;

	String Value;
	if (!m_IniFile.GetValue(pszValueName, &Value))
		return false;

	*pValue = std::move(Value);

	return true;
}


bool CSettings::Write(LPCTSTR pszValueName, const String &Value)
{
	return Write(pszValueName, Value.c_str());
}


bool CSettings::Read(LPCTSTR pszValueName, bool *pfData)
{
	if (pfData == nullptr)
		return false;
	TCHAR szData[8];
	if (!Read(pszValueName, szData, lengthof(szData)))
		return false;
	const auto value = SettingsParsing::ParseBool(std::wstring_view(szData), [](auto A, auto B) {
		// Buffer and static token arrays are NUL terminated; retain lstrcmpi.
		return ::lstrcmpi(A.data(), B.data()) == 0;
	});
	if (!value)
		return false;
	*pfData = *value;
	return true;
}


bool CSettings::Write(LPCTSTR pszValueName, bool fData)
{
	// よく考えたら否定文もあるので yes/no は変だが…
	// (その昔、iniファイルを直接編集して設定するようにしていた頃の名残)
	return Write(pszValueName, fData ? TEXT("yes") : TEXT("no"));
}


bool CSettings::Read(LPCTSTR pszValueName, double *pData)
{
	if (pData == nullptr)
		return false;

	String Value;

	if (!Read(pszValueName, &Value))
		return false;

	*pData = std::_tcstod(Value.c_str(), nullptr);

	return true;
}


bool CSettings::Write(LPCTSTR pszValueName, double Data, int Digits)
{
	TCHAR szText[64];

	StringFormat(szText, TEXT("{:.{}f}"), Data, Digits);
	return Write(pszValueName, szText);
}


bool CSettings::Read(LPCTSTR pszValueName, float *pData)
{
	if (pData == nullptr)
		return false;

	double Value;

	if (!Read(pszValueName, &Value))
		return false;

	*pData = static_cast<float>(Value);

	return true;
}


bool CSettings::ReadColor(LPCTSTR pszValueName, COLORREF *pcrData)
{
	if (pcrData == nullptr)
		return false;
	TCHAR szText[8];
	if (!Read(pszValueName, szText, lengthof(szText)))
		return false;
	const auto color = SettingsParsing::ParseColor(std::wstring_view(szText));
	if (!color)
		return false;
	*pcrData = color->GetCOLORREF();
	return true;
}


bool CSettings::WriteColor(LPCTSTR pszValueName, COLORREF crData)
{
	TCHAR szText[8];

	StringFormat(
		szText, TEXT("#{:02x}{:02x}{:02x}"),
		GetRValue(crData), GetGValue(crData), GetBValue(crData));
	return Write(pszValueName, szText);
}


namespace
{
constexpr unsigned int FONT_FLAG_ITALIC    = 0x0001U;
constexpr unsigned int FONT_FLAG_UNDERLINE = 0x0002U;
constexpr unsigned int FONT_FLAG_STRIKEOUT = 0x0004U;
}

bool CSettings::Read(LPCTSTR pszValueName, LOGFONT *pFont)
{
	TCHAR szData[LF_FACESIZE + 32];
	if (!Read(pszValueName, szData, sizeof(szData) / sizeof(TCHAR)) || szData[0] == '\0')
		return false;

	return SettingsParsing::ReadFontFields(std::basic_string_view<TCHAR>(szData),
		[&](std::size_t Index, std::basic_string_view<TCHAR> Field) {
			// szData already limits every borrowed field to 63 characters.
			TCHAR value[LF_FACESIZE + 32];
			std::copy(Field.begin(), Field.end(), value);
			value[Field.size()] = 0;
			switch (Index) {
			case 0:
				StringCopy(pFont->lfFaceName, value);
				pFont->lfWidth = 0;
				pFont->lfEscapement = 0;
				pFont->lfOrientation = 0;
				pFont->lfWeight = FW_NORMAL;
				pFont->lfItalic = 0;
				pFont->lfUnderline = 0;
				pFont->lfStrikeOut = 0;
				pFont->lfCharSet = DEFAULT_CHARSET;
				pFont->lfOutPrecision = OUT_DEFAULT_PRECIS;
				pFont->lfClipPrecision = CLIP_DEFAULT_PRECIS;
				pFont->lfQuality = DRAFT_QUALITY;
				pFont->lfPitchAndFamily = DEFAULT_PITCH | FF_DONTCARE;
				break;
			case 1:
				pFont->lfHeight = ::StrToInt(value);
				break;
			case 2:
				pFont->lfWeight = ::StrToInt(value);
				break;
			case 3:
				{
					const unsigned int Flags = StrToUInt(value);
					pFont->lfItalic = (Flags & FONT_FLAG_ITALIC) != 0;
					pFont->lfUnderline = (Flags & FONT_FLAG_UNDERLINE) != 0;
					pFont->lfStrikeOut = (Flags & FONT_FLAG_STRIKEOUT) != 0;
				}
				break;
			}
		});
}


bool CSettings::Write(LPCTSTR pszValueName, const LOGFONT *pFont)
{
	TCHAR szData[LF_FACESIZE + 32];
	unsigned int Flags = 0;

	if (pFont->lfItalic)
		Flags |= FONT_FLAG_ITALIC;
	if (pFont->lfUnderline)
		Flags |= FONT_FLAG_UNDERLINE;
	if (pFont->lfStrikeOut)
		Flags |= FONT_FLAG_STRIKEOUT;
	StringFormat(
		szData, TEXT("{},{},{},{}"),
		pFont->lfFaceName, pFont->lfHeight, pFont->lfWeight, Flags);
	return Write(pszValueName, szData);
}




CSettingsBase::CSettingsBase()
	: m_pszSection(TEXT("Settings"))
{
}


CSettingsBase::CSettingsBase(LPCTSTR pszSection)
	: m_pszSection(pszSection)
{
}


bool CSettingsBase::LoadSettings(CSettings &Settings)
{
	if (!Settings.SetSection(m_pszSection))
		return false;
	return ReadSettings(Settings);
}


bool CSettingsBase::SaveSettings(CSettings &Settings)
{
	if (!Settings.SetSection(m_pszSection))
		return false;
	return WriteSettings(Settings);
}


bool CSettingsBase::LoadSettings(LPCTSTR pszFileName)
{
	CSettings Settings;

	if (!Settings.Open(pszFileName, CSettings::OpenFlag::Read))
		return false;
	return LoadSettings(Settings);
}


bool CSettingsBase::SaveSettings(LPCTSTR pszFileName)
{
	CSettings Settings;

	if (!Settings.Open(pszFileName, CSettings::OpenFlag::Write))
		return false;
	return SaveSettings(Settings);
}


} // namespace TVTest
