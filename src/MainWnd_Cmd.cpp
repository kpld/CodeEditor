#include "stdafx.h"
#include "MainWnd.h"

#include <control/STabCtrl.h>

#include <Scintilla.h>

#include <shellapi.h>
#include <stdlib.h>

#include "EncodingUtil.h"
#include "FindReplaceDlg.h"
#include "I18n.h"
#include "InputDlg.h"
#include "LangDef.h"
#include "Theme.h"
#include "AboutWnd.h"

// ===========================================================================
// 命令分发
// ===========================================================================
void CMainWnd::ExecuteCommand(int nCmdId)
{
    // ---- 语言菜单：id = CMD_LANG_BASE + 语言表下标 ----
    if (nCmdId >= CMD_LANG_BASE && nCmdId < CMD_LANG_BASE + LANG_MENU_COUNT)
    {
        CDocument *pDoc = GetCurDoc();
        if (pDoc && pDoc->GetEditor())
        {
            pDoc->SetLanguage(nCmdId - CMD_LANG_BASE);
            SyncDocLanguage(pDoc);
        }
        return;
    }

    CDocument       *pDoc = GetCurDoc();
    CCodeEditorCtrl *pEditor = pDoc ? pDoc->GetEditor() : NULL;

    switch (nCmdId)
    {
    // ---------------------------------------------------------------- 文件
    case CMD_FILE_NEW:
        NewDocument(L"", false, true);
        break;

    case CMD_FILE_OPEN:
    {
        std::vector<std::wstring> files;
        if (PromptOpenFile(files))
        {
            for (size_t i = 0; i < files.size(); i++)
                OpenFile(files[i]);
        }
        break;
    }

    case CMD_FILE_RELOAD:
        if (pDoc && !pDoc->GetPath().empty())
        {
            if (pDoc->IsModified())
            {
                if (SMessageBox(GetHwnd(), I18n::T(L"重新载入会丢弃未保存的修改，继续？"),
                                I18n::T(L"重新载入"), MB_YESNO | MB_ICONQUESTION) != IDYES)
                    break;
            }
            std::wstring strError;
            if (!pDoc->LoadFromFile(pDoc->GetPath(), strError))
                SMessageBox(GetHwnd(), strError.c_str(), I18n::T(L"重新载入失败"), MB_OK | MB_ICONERROR);
            else if (pDoc->GetEditor())
            {
                pDoc->GetEditor()->SetEolMode(pDoc->GetEol());
                UpdateTabTitle(pDoc);
                UpdateWindowTitle();
                UpdateStatusBar();
            }
        }
        break;

    case CMD_FILE_SAVE:
        if (pDoc)
            SaveDocument(pDoc, false);
        break;

    case CMD_FILE_SAVEAS:
        if (pDoc)
            SaveDocument(pDoc, true);
        break;

    case CMD_FILE_SAVEALL:
    {
        std::vector<CDocument *> docs = m_docs;
        for (size_t i = 0; i < docs.size(); i++)
        {
            if (docs[i]->IsModified() || docs[i]->GetPath().empty())
                SaveDocument(docs[i], false);
        }
        break;
    }

    case CMD_FILE_CLOSE:
        if (CloseDocument(GetCurTabIndex(), false) && m_docs.empty())
            NewDocument(L"", false, true);
        break;

    case CMD_FILE_CLOSEALL:
        if (CloseAllDocuments(false) && m_docs.empty())
            NewDocument(L"", false, true);
        break;

    case CMD_FILE_CLOSEOTHER:
    {
        int nCur = GetCurTabIndex();
        for (int i = (int)m_docs.size() - 1; i >= 0; i--)
        {
            if (i == nCur)
                continue;
            if (!CloseDocument(i, false))
                break;
        }
        break;
    }

    case CMD_FILE_OPENFOLDER:
        if (pDoc && !pDoc->GetPath().empty())
        {
#ifdef _WIN32
            std::wstring strArgs = L"/select,\"" + pDoc->GetPath() + L"\"";
            ::ShellExecuteW(NULL, L"open", L"explorer.exe", strArgs.c_str(), NULL, SW_SHOWNORMAL);
#else
            // Linux/macOS：打开了文件所在目录（在文件管理器里精确选中文件需要
            // 各桌面环境自己的 D-Bus 接口，这里用跨发行版可用的 xdg-open）。
            std::wstring strPath = pDoc->GetPath();
            size_t       nSlash = strPath.find_last_of(L"\\/");
            std::wstring strDir = (nSlash == std::wstring::npos) ? L"." : strPath.substr(0, nSlash);
            if (strDir.empty())
                strDir = L"/";
            ::ShellExecuteW(NULL, L"open", L"xdg-open", strDir.c_str(), NULL, SW_SHOWNORMAL);
#endif
        }
        break;

    case CMD_FILE_EXIT:
        OnClose();
        break;

    // ---------------------------------------------------------------- 编辑
    case CMD_EDIT_UNDO:
        if (pEditor)
            pEditor->SendEditor(SCI_UNDO);
        break;
    case CMD_EDIT_REDO:
        if (pEditor)
            pEditor->SendEditor(SCI_REDO);
        break;
    case CMD_EDIT_CUT:
        if (pEditor)
            pEditor->SendEditor(SCI_CUT);
        break;
    case CMD_EDIT_COPY:
        if (pEditor)
            pEditor->SendEditor(SCI_COPY);
        break;
    case CMD_EDIT_PASTE:
        if (pEditor)
            pEditor->SendEditor(SCI_PASTE);
        break;
    case CMD_EDIT_DELETE:
        if (pEditor)
            pEditor->SendEditor(SCI_CLEAR);
        break;
    case CMD_EDIT_SELECTALL:
        if (pEditor)
            pEditor->SelectAllText();
        break;
    case CMD_EDIT_DUP_LINE:
        if (pEditor)
            pEditor->DuplicateLine();
        break;
    case CMD_EDIT_DEL_LINE:
        if (pEditor)
            pEditor->DeleteCurrentLine();
        break;
    case CMD_EDIT_MOVEUP:
        if (pEditor)
            pEditor->MoveLineUp();
        break;
    case CMD_EDIT_MOVEDOWN:
        if (pEditor)
            pEditor->MoveLineDown();
        break;
    case CMD_EDIT_COMMENT:
        if (pEditor)
            pEditor->ToggleLineComment();
        break;
    case CMD_EDIT_BLOCKCOMMENT:
        if (pEditor)
            pEditor->ToggleBlockComment();
        break;
    case CMD_EDIT_UPPER:
        if (pEditor)
            pEditor->TransformSelection(true);
        break;
    case CMD_EDIT_LOWER:
        if (pEditor)
            pEditor->TransformSelection(false);
        break;
    case CMD_EDIT_INDENT:
        if (pEditor)
            pEditor->IndentSelection(true);
        break;
    case CMD_EDIT_OUTDENT:
        if (pEditor)
            pEditor->IndentSelection(false);
        break;
    case CMD_EDIT_TRIM:
        if (pEditor)
            pEditor->TrimTrailingWhitespace();
        break;

    // ---------------------------------------------------------------- 搜索
    case CMD_SEARCH_FIND:
        ShowFindReplace(false);
        break;
    case CMD_SEARCH_REPLACE:
        ShowFindReplace(true);
        break;
    case CMD_SEARCH_NEXT:
        DoFindNext(true);
        break;
    case CMD_SEARCH_PREV:
        DoFindNext(false);
        break;
    case CMD_SEARCH_GOTO:
        if (pEditor)
        {
            std::wstring strDlgTitle = I18n::T(L"转到行").c_str();
            std::wstring strDlgPrompt = I18n::T(L"行号：").c_str();
            CInputDlg dlg(strDlgTitle, strDlgPrompt, L"");
            if (dlg.DoModal(GetHwnd()) == IDOK)
            {
                int nLine = _wtoi(dlg.GetValue().c_str());
                if (nLine > 0)
                    pEditor->GotoLine(nLine);
            }
        }
        break;
    case CMD_SEARCH_MARKALL:
        if (pEditor && !m_strFind.empty())
        {
            CCodeEditorCtrl::SSearchOptions opt;
            opt.bMatchCase = m_bFindCase;
            opt.bWholeWord = m_bFindWhole;
            opt.bRegex = m_bFindRegex;
            int nCount = pEditor->MarkAll(m_strFind, opt);
            wchar_t szBuf[64] = {0};
            swprintf(szBuf, 64, I18n::T(L"共标记 %d 处"), nCount);
            if (m_pTxtSel)
                m_pTxtSel->SetWindowText(szBuf);
        }
        else
        {
            ShowFindReplace(false);
        }
        break;

    // ---------------------------------------------------------------- 视图
    case CMD_VIEW_LINENUM:
        m_bShowLineNumber = !m_bShowLineNumber;
        for (size_t i = 0; i < m_docs.size(); i++)
        {
            if (m_docs[i]->GetEditor())
                m_docs[i]->GetEditor()->SetShowLineNumber(m_bShowLineNumber);
        }
        SaveConfig();
        break;
    case CMD_VIEW_WRAP:
        m_bWordWrap = !m_bWordWrap;
        for (size_t i = 0; i < m_docs.size(); i++)
        {
            if (m_docs[i]->GetEditor())
                m_docs[i]->GetEditor()->SetWordWrap(m_bWordWrap);
        }
        SaveConfig();
        break;
    case CMD_VIEW_WHITESPACE:
        m_bShowWhitespace = !m_bShowWhitespace;
        for (size_t i = 0; i < m_docs.size(); i++)
        {
            if (m_docs[i]->GetEditor())
                m_docs[i]->GetEditor()->SetShowWhitespace(m_bShowWhitespace);
        }
        SaveConfig();
        break;
    case CMD_VIEW_GUIDES:
        m_bIndentGuides = !m_bIndentGuides;
        for (size_t i = 0; i < m_docs.size(); i++)
        {
            if (m_docs[i]->GetEditor())
                m_docs[i]->GetEditor()->SetShowIndentGuides(m_bIndentGuides);
        }
        SaveConfig();
        break;
    case CMD_VIEW_CARETLINE:
        m_bCaretLine = !m_bCaretLine;
        for (size_t i = 0; i < m_docs.size(); i++)
        {
            if (m_docs[i]->GetEditor())
                m_docs[i]->GetEditor()->SetHighlightCaretLine(m_bCaretLine);
        }
        SaveConfig();
        break;

    case CMD_VIEW_FOLDMARGIN:
        m_bFoldMargin = !m_bFoldMargin;
        for (size_t i = 0; i < m_docs.size(); i++)
        {
            if (m_docs[i]->GetEditor())
                m_docs[i]->GetEditor()->SetFoldingEnabled(m_bFoldMargin);
        }
        SaveConfig();
        break;
    case CMD_VIEW_FOLD_TOGGLE:
        if (pEditor)
            pEditor->ToggleFoldAtCaret();
        break;
    case CMD_VIEW_FOLD_ALL:
        if (pEditor)
            pEditor->FoldAll();
        break;
    case CMD_VIEW_UNFOLD_ALL:
        if (pEditor)
            pEditor->UnfoldAll();
        break;

    case CMD_VIEW_ZOOMIN:
        if (pEditor)
            pEditor->ZoomIn();
        UpdateStatusBar();
        break;
    case CMD_VIEW_ZOOMOUT:
        if (pEditor)
            pEditor->ZoomOut();
        UpdateStatusBar();
        break;
    case CMD_VIEW_ZOOMRESET:
        if (pEditor)
            pEditor->ZoomReset();
        UpdateStatusBar();
        break;

    case CMD_VIEW_THEME_LIGHT:
        m_nTheme = Theme::LIGHT;
        ApplyThemeToAll();
        // 下拉菜单（SMenuEx）配色由 ApplyChromeTheme -> ApplyMenuThemeAll 即时下发，无需重启。
        SaveConfig();
        break;
    case CMD_VIEW_THEME_DARK:
        m_nTheme = Theme::DARK;
        ApplyThemeToAll();
        SaveConfig();
        break;

    case CMD_VIEW_FULLSCREEN: // 最大化 / 还原（手动最大化到工作区，状态栏不被任务栏遮挡）
        if (IsMaximized())
            OnRestore();
        else
            OnMaximize();
        break;

    case CMD_VIEW_TOOLBAR:
        OnToggleToolbar();
        break;

    case CMD_VIEW_STATUSBAR:
        OnToggleStatusBar();
        break;

    // ---------------------------------------------------------------- 多语言
    case CMD_VIEW_LANG_ZH:
    case CMD_VIEW_LANG_EN:
    {
        const int nLang = (nCmdId == CMD_VIEW_LANG_EN) ? I18n::EN : I18n::ZH;
        if (nLang == I18n::Current())
            break;
        if (!I18n::SetLanguage(nLang))
        {
            SMessageBox(GetHwnd(), I18n::T(L"切换语言失败。").c_str(), L"CodeEditor",
                        MB_OK | MB_ICONERROR);
            break;
        }
        // UM_SETLANGUAGE 是 SHostMgr 异步广播；等各宿主重译完 XML 文本后，
        // 再刷新用 SetWindowText 设置的动态文本（标题 / 状态栏 / 对话框按钮）。
        ::PostMessage(GetHwnd(), WM_APP + 0x35, 0, 0);
        break;
    }

    // ---------------------------------------------------------------- 编码
    case CMD_ENC_UTF8:
    case CMD_ENC_UTF8_BOM:
    case CMD_ENC_ANSI:
    case CMD_ENC_UTF16LE:
    case CMD_ENC_UTF16BE:
        if (pDoc)
        {
            EFileEncoding enc = ENC_UTF8;
            if (nCmdId == CMD_ENC_UTF8_BOM)
                enc = ENC_UTF8_BOM;
            else if (nCmdId == CMD_ENC_ANSI)
                enc = ENC_ANSI;
            else if (nCmdId == CMD_ENC_UTF16LE)
                enc = ENC_UTF16LE;
            else if (nCmdId == CMD_ENC_UTF16BE)
                enc = ENC_UTF16BE;
            pDoc->SetEncoding(enc);
            UpdateStatusBar();
        }
        break;

    case CMD_EOL_CRLF:
    case CMD_EOL_LF:
    case CMD_EOL_CR:
        if (pDoc && pEditor)
        {
            int nMode = SC_EOL_CRLF;
            ELineEnding eol = EOL_CRLF;
            if (nCmdId == CMD_EOL_LF)
            {
                nMode = SC_EOL_LF;
                eol = EOL_LF;
            }
            else if (nCmdId == CMD_EOL_CR)
            {
                nMode = SC_EOL_CR;
                eol = EOL_CR;
            }
            pEditor->SendEditor(SCI_CONVERTEOLS, nMode);
            pEditor->SetEolMode(eol);
            pDoc->SetEol(eol);
            UpdateStatusBar();
        }
        break;

    // ---------------------------------------------------------------- 标签页切换
    case CMD_TAB_NEXT:
    case CMD_TAB_PREV:
        if (m_pTab && !m_docs.empty())
        {
            int nCur = m_pTab->GetCurSel();
            int nCount = (int)m_docs.size();
            int nNext = (nCmdId == CMD_TAB_NEXT) ? (nCur + 1) % nCount : (nCur - 1 + nCount) % nCount;
            m_pTab->SetCurSel(nNext);
        }
        break;

    // ---------------------------------------------------------------- 帮助
    case CMD_HELP_ABOUT:
    {
        // 顶部已有标题，正文不重复一遍；所有平台统一用 SOUI 自绘关于窗口，
        // 才能跟随应用亮/暗主题，并在 Linux/macOS 保持一致外观。
        // 正文用生成器保存：语言切换后由 OnDeferredLangRefresh 重建，
        // 因为 SetWindowText 设的文本不会被 SOUI 翻译器自动重译。
        auto fnBody = []() -> std::wstring
        {
            return std::wstring(I18n::T(L"基于 SOUI4 界面框架 + Scintilla 编辑引擎，\n")) +
                   std::wstring(I18n::T(L"支持 71 种语言的语法高亮、查找替换、多标签、\n")) +
                   std::wstring(I18n::T(L"多编码读写与浅色/深色两套配色。"));
        };

        CAboutWnd &dlgAbout = CAboutWnd::Instance();
        if (!::IsWindow(dlgAbout.m_hWnd))
            dlgAbout.CreateEx(GetHwnd(), WS_POPUP | WS_CLIPCHILDREN, WS_EX_TOOLWINDOW,
                              0, 0, 440, 264);
        dlgAbout.SetBodyBuilder(fnBody);
        dlgAbout.ApplyTheme(Theme::Get(m_nTheme));
        dlgAbout.ShowCentered(GetHwnd());
        break;
    }

    default:
        break;
    }

    UpdateStatusBar();
}

// ===========================================================================
// 查找 / 替换
// ===========================================================================
void CMainWnd::SetFindParams(const std::wstring &strFind, const std::wstring &strReplace, bool bCase,
                             bool bWhole, bool bRegex)
{
    m_strFind = strFind;
    m_strReplace = strReplace;
    m_bFindCase = bCase;
    m_bFindWhole = bWhole;
    m_bFindRegex = bRegex;
}

void CMainWnd::ShowFindReplace(bool bReplace)
{
    CFindReplaceDlg dlg(this, bReplace);
    dlg.SetParams(m_strFind, m_strReplace, m_bFindCase, m_bFindWhole, m_bFindRegex);
    dlg.DoModal(GetHwnd());
}

bool CMainWnd::DoFindNext(bool bForward)
{
    CDocument *pDoc = GetCurDoc();
    if (!pDoc || !pDoc->GetEditor())
        return false;

    if (m_strFind.empty())
    {
        ShowFindReplace(false);
        return false;
    }

    CCodeEditorCtrl::SSearchOptions opt;
    opt.bMatchCase = m_bFindCase;
    opt.bWholeWord = m_bFindWhole;
    opt.bRegex = m_bFindRegex;
    opt.bForward = bForward;
    opt.bWrap = true;

    bool bFound = pDoc->GetEditor()->FindNext(m_strFind, opt);
    if (!bFound)
        SMessageBox(GetHwnd(), I18n::T(L"找不到指定的内容。"), I18n::T(L"查找"), MB_OK | MB_ICONINFORMATION);
    return bFound;
}

void CMainWnd::DoReplace(bool bAll)
{
    CDocument *pDoc = GetCurDoc();
    if (!pDoc || !pDoc->GetEditor())
        return;
    if (m_strFind.empty())
    {
        ShowFindReplace(true);
        return;
    }

    CCodeEditorCtrl::SSearchOptions opt;
    opt.bMatchCase = m_bFindCase;
    opt.bWholeWord = m_bFindWhole;
    opt.bRegex = m_bFindRegex;
    opt.bForward = true;
    opt.bWrap = true;

    if (bAll)
    {
        int nCount = pDoc->GetEditor()->ReplaceAll(m_strFind, m_strReplace, opt);
        wchar_t szBuf[128] = {0};
        swprintf(szBuf, 128, I18n::T(L"已替换 %d 处。"), nCount);
        SMessageBox(GetHwnd(), szBuf, L"全部替换", MB_OK | MB_ICONINFORMATION);
    }
    else
    {
        pDoc->GetEditor()->ReplaceCurrent(m_strFind, m_strReplace, opt);
    }
    UpdateStatusBar();
}
