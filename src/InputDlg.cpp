#include "stdafx.h"
#include "InputDlg.h"

#include "ids.h"

CInputDlg::CInputDlg(const std::wstring &strTitle, const std::wstring &strPrompt,
                     const std::wstring &strDefault)
    : SHostDialog(_T("layout:dlg_input"))
    , m_strTitle(strTitle)
    , m_strPrompt(strPrompt)
    , m_strDefault(strDefault)
{
}

BOOL CInputDlg::OnInitDialog(HWND /*wndFocus*/, LPARAM /*lInitParam*/)
{
    SWindow *pTitle = FindChildByName(L"txt_dlg_title");
    if (pTitle)
        pTitle->SetWindowText(m_strTitle.c_str());

    SWindow *pPrompt = FindChildByName(L"txt_prompt");
    if (pPrompt)
        pPrompt->SetWindowText(m_strPrompt.c_str());

    SWindow *pEdit = FindChildByName(L"edit_value");
    if (pEdit)
    {
        pEdit->SetWindowText(m_strDefault.c_str());
        pEdit->SetFocus();
    }
    return TRUE;
}

std::wstring CInputDlg::GetValue()
{
    SWindow *pEdit = FindChildByName(L"edit_value");
    if (!pEdit)
        return m_strDefault;
    return std::wstring(pEdit->GetWindowText().c_str());
}

void CInputDlg::OnOk()
{
    EndDialog(IDOK);
}

void CInputDlg::OnClose()
{
    EndDialog(IDCANCEL);
}
