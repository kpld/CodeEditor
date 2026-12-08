#include "stdafx.h"
#include "FindReplaceDlg.h"

#include "I18n.h"
#include "MainWnd.h"
#include "ids.h"

CFindReplaceDlg::CFindReplaceDlg(CMainWnd *pOwner, bool bReplaceMode)
    : SHostDialog(_T("layout:dlg_find"))
    , m_pOwner(pOwner)
    , m_bReplaceMode(bReplaceMode)
    , m_bCase(false)
    , m_bWhole(false)
    , m_bRegex(false)
{
}

CFindReplaceDlg::~CFindReplaceDlg()
{
}

void CFindReplaceDlg::SetParams(const std::wstring &strFind, const std::wstring &strReplace,
                                bool bCase, bool bWhole, bool bRegex)
{
    m_strFind = strFind;
    m_strReplace = strReplace;
    m_bCase = bCase;
    m_bWhole = bWhole;
    m_bRegex = bRegex;
}

std::wstring CFindReplaceDlg::GetFindText()
{
    SWindow *pEdit = FindChildByName(L"edit_find");
    if (!pEdit)
        return m_strFind;
    return std::wstring(pEdit->GetWindowText().c_str());
}

std::wstring CFindReplaceDlg::GetReplaceText()
{
    SWindow *pEdit = FindChildByName(L"edit_replace");
    if (!pEdit)
        return m_strReplace;
    return std::wstring(pEdit->GetWindowText().c_str());
}

bool CFindReplaceDlg::IsMatchCase()
{
    SWindow *pChk = FindChildByName(L"chk_case");
    return pChk && pChk->IsChecked();
}

bool CFindReplaceDlg::IsWholeWord()
{
    SWindow *pChk = FindChildByName(L"chk_whole");
    return pChk && pChk->IsChecked();
}

bool CFindReplaceDlg::IsRegex()
{
    SWindow *pChk = FindChildByName(L"chk_regex");
    return pChk && pChk->IsChecked();
}

BOOL CFindReplaceDlg::OnInitDialog(HWND /*wndFocus*/, LPARAM /*lInitParam*/)
{
    // 标题
    SWindow *pTitle = FindChildByName(L"txt_dlg_title");
    if (pTitle)
        pTitle->SetWindowText(I18n::T(m_bReplaceMode ? L"替换" : L"查找"));

    // 查找/替换内容
    SWindow *pFind = FindChildByName(L"edit_find");
    if (pFind)
        pFind->SetWindowText(m_strFind.c_str());
    SWindow *pReplace = FindChildByName(L"edit_replace");
    if (pReplace)
        pReplace->SetWindowText(m_strReplace.c_str());

    // 选项
    SWindow *pChk = FindChildByName(L"chk_case");
    if (pChk)
        pChk->SetCheck(m_bCase);
    pChk = FindChildByName(L"chk_whole");
    if (pChk)
        pChk->SetCheck(m_bWhole);
    pChk = FindChildByName(L"chk_regex");
    if (pChk)
        pChk->SetCheck(m_bRegex);

    // 查找模式下隐藏替换相关内容。
    // 注意：仅 SetVisible(FALSE) 不够——SOUI 的线性布局只在
    // (!IsDisplay() && !IsVisible()) 时才跳过子项，display 仍为 TRUE 时按钮
    // 虽不可见但仍占位。必须同时把 display 置 0 才能真正从布局中移除，
    // 这样按钮行末尾的 weight 占位符才能把按钮推到右侧。
    if (!m_bReplaceMode)
    {
        SWindow *pRow = FindChildByName(L"row_replace");
        if (pRow)
        {
            pRow->SetVisible(FALSE);
            pRow->SetAttribute(L"display", L"0");
        }
        SWindow *pBtn = FindChildByName(L"btn_replace");
        if (pBtn)
        {
            pBtn->SetVisible(FALSE);
            pBtn->SetAttribute(L"display", L"0");
        }
        pBtn = FindChildByName(L"btn_replace_all");
        if (pBtn)
        {
            pBtn->SetVisible(FALSE);
            pBtn->SetAttribute(L"display", L"0");
        }
    }

    if (pFind)
        pFind->SetFocus();

    return TRUE;
}

void CFindReplaceDlg::OnClose()
{
    EndDialog(IDCANCEL);
}

void CFindReplaceDlg::OnFindNext()
{
    if (!m_pOwner)
        return;
    PushParamsToOwner();
    m_pOwner->DoFindNext(true);
}

void CFindReplaceDlg::OnFindPrev()
{
    if (!m_pOwner)
        return;
    PushParamsToOwner();
    m_pOwner->DoFindNext(false);
}

void CFindReplaceDlg::OnReplace()
{
    if (!m_pOwner)
        return;
    PushParamsToOwner();
    m_pOwner->DoReplace(false);
}

void CFindReplaceDlg::OnReplaceAll()
{
    if (!m_pOwner)
        return;
    PushParamsToOwner();
    m_pOwner->DoReplace(true);
}

// 把对话框上的当前输入同步回主窗口（主窗口据此执行查找/替换）
void CFindReplaceDlg::PushParamsToOwner()
{
    if (!m_pOwner)
        return;
    m_pOwner->SetFindParams(GetFindText(), GetReplaceText(), IsMatchCase(), IsWholeWord(),
                            IsRegex());
}

void CFindReplaceDlg::OnBtnClose()
{
    EndDialog(IDCANCEL);
}
