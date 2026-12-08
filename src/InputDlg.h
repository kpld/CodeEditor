#pragma once

#include "stdafx.h"

#include <string>

#include "ids.h"

/**
 * @class CInputDlg
 * @brief 通用单行输入对话框（用于“转到行”等场景）。
 */
class CInputDlg : public SHostDialog
{
  public:
    CInputDlg(const std::wstring &strTitle, const std::wstring &strPrompt,
              const std::wstring &strDefault);

    std::wstring GetValue();

  protected:
    BOOL OnInitDialog(HWND wndFocus, LPARAM lInitParam);
    void OnClose();
    void OnOk();

    EVENT_MAP_BEGIN()
        EVENT_ID_COMMAND(IDC_INPUT_OK, OnOk)
        EVENT_ID_COMMAND(IDC_INPUT_CANCEL, OnClose)
        EVENT_ID_COMMAND(IDC_BTN_CLOSE, OnClose)
    EVENT_MAP_END2(SHostDialog)

    BEGIN_MSG_MAP_EX(CInputDlg)
        MSG_WM_INITDIALOG(OnInitDialog)
        MSG_WM_CLOSE(OnClose)
        CHAIN_MSG_MAP(SHostDialog)
    END_MSG_MAP()

  private:
    std::wstring m_strTitle;
    std::wstring m_strPrompt;
    std::wstring m_strDefault;
};
