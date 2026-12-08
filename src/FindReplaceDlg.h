#pragma once

#include "stdafx.h"

#include <string>

#include "ids.h"

class CMainWnd;

/**
 * @class CFindReplaceDlg
 * @brief 查找 / 替换对话框（模态）。查找结果直接作用到主窗口当前编辑器。
 */
class CFindReplaceDlg : public SHostDialog
{
  public:
    CFindReplaceDlg(CMainWnd *pOwner, bool bReplaceMode);
    virtual ~CFindReplaceDlg();

    bool IsReplaceMode() const
    {
        return m_bReplaceMode;
    }

    void SetParams(const std::wstring &strFind, const std::wstring &strReplace, bool bCase,
                   bool bWhole, bool bRegex);

    std::wstring GetFindText();
    std::wstring GetReplaceText();
    bool         IsMatchCase();
    bool         IsWholeWord();
    bool         IsRegex();

  protected:
    BOOL OnInitDialog(HWND wndFocus, LPARAM lInitParam);
    void OnClose();

    void OnFindNext();
    void OnFindPrev();
    void OnReplace();
    void OnReplaceAll();
    void OnBtnClose();
    void PushParamsToOwner();

    EVENT_MAP_BEGIN()
        EVENT_ID_COMMAND(IDC_FIND_NEXT, OnFindNext)
        EVENT_ID_COMMAND(IDC_FIND_PREV, OnFindPrev)
        EVENT_ID_COMMAND(IDC_REPLACE, OnReplace)
        EVENT_ID_COMMAND(IDC_REPLACE_ALL, OnReplaceAll)
        EVENT_ID_COMMAND(IDC_FIND_CLOSE, OnBtnClose)
        EVENT_ID_COMMAND(IDC_BTN_CLOSE, OnBtnClose)
    EVENT_MAP_END2(SHostDialog)

    BEGIN_MSG_MAP_EX(CFindReplaceDlg)
        MSG_WM_INITDIALOG(OnInitDialog)
        MSG_WM_CLOSE(OnClose)
        CHAIN_MSG_MAP(SHostDialog)
    END_MSG_MAP()

  private:
    CMainWnd    *m_pOwner;
    bool         m_bReplaceMode;
    std::wstring m_strFind;
    std::wstring m_strReplace;
    bool         m_bCase;
    bool         m_bWhole;
    bool         m_bRegex;
};
