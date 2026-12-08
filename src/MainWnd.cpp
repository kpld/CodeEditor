#include "stdafx.h"
#include "MainWnd.h"

#include <control/STabCtrl.h>
#include <control/SMenuBar.h>
#include <helper/SMenuEx.h>

#include <Scintilla.h>

#include <FileHelper.h>
#include <shellapi.h>
#include <stdio.h>

#include "EncodingUtil.h"
#include "FindReplaceDlg.h"
#include "I18n.h"
#include "InputDlg.h"
#include "LangDef.h"
#include "Theme.h"
#include "AboutWnd.h"
#include "TabCtrlEx.h"

namespace
{
std::wstring GetExeDir()
{
    wchar_t szPath[MAX_PATH] = {0};
    ::GetModuleFileNameW(NULL, szPath, MAX_PATH);
    std::wstring strPath = szPath;
    size_t pos = strPath.find_last_of(L"\\/");
    if (pos != std::wstring::npos)
        strPath = strPath.substr(0, pos);
    return strPath;
}

std::wstring GetIniPath()
{
    return GetExeDir() + L"\\CodeEditor.ini";
}

std::wstring GetSessionPath()
{
    return GetExeDir() + L"\\session.txt";
}

// 把标签标题里的特殊字符转义，避免拼进 XML 时出错
std::wstring EscapeXml(const std::wstring &str)
{
    std::wstring out;
    out.reserve(str.size() + 8);
    for (size_t i = 0; i < str.size(); i++)
    {
        switch (str[i])
        {
        case L'&':
            out += L"&amp;";
            break;
        case L'<':
            out += L"&lt;";
            break;
        case L'>':
            out += L"&gt;";
            break;
        case L'"':
            out += L"&quot;";
            break;
        case L'\'':
            out += L"&apos;";
            break;
        default:
            out += str[i];
            break;
        }
    }
    return out;
}

const wchar_t *kOpenFilter =
    L"所有支持的文件\0*.c;*.h;*.cpp;*.hpp;*.cc;*.cxx;*.cs;*.java;*.js;*.ts;*.css;*.html;*.xml;*.py;*.sql;*.lua;*.sh;*.bat;*.ps1;*.vb;*.pl;*.pas;*.md;*.json;*.ini;*.txt\0"
    L"所有文件 (*.*)\0*.*\0\0";
} // namespace

CMainWnd::CMainWnd()
    : SHostWnd(_T("layout:xml_main_wnd"))
    , m_pTab(NULL)
    , m_pToolbar(NULL)
    , m_pTxtPos(NULL)
    , m_pTxtSel(NULL)
    , m_pTxtLen(NULL)
    , m_pTxtEnc(NULL)
    , m_pTxtEol(NULL)
    , m_pTxtLang(NULL)
    , m_pTxtMode(NULL)
    , m_pTxtZoom(NULL)
    , m_pTxtCaption(NULL)
    , m_pBtnMax(NULL)
    , m_pBtnRestore(NULL)
    , m_pCaption(NULL)
    , m_pMenuBar(NULL)
    , m_pBody(NULL)
    , m_pStatus(NULL)
    , m_pBtnMin(NULL)
    , m_pBtnClose(NULL)
    , m_nUntitledSeq(1)
    , m_nTheme(Theme::LIGHT)
    , m_bMaximized(false)
    , m_bShowLineNumber(true)
    , m_bWordWrap(false)
    , m_bShowWhitespace(false)
    , m_bIndentGuides(false)
    , m_bCaretLine(true)
    , m_bFoldMargin(true)
    , m_nTabWidth(4)
    , m_bFindCase(false)
    , m_bFindWhole(false)
    , m_bFindRegex(false)
    , m_pFindDlg(NULL)
    , m_bClosing(false)
{
}

CMainWnd::~CMainWnd()
{
    for (size_t i = 0; i < m_docs.size(); i++)
        delete m_docs[i];
    m_docs.clear();
}

std::vector<std::wstring> CMainWnd::s_startupFiles;

void CMainWnd::SetStartupFiles(const std::vector<std::wstring> &files)
{
    s_startupFiles = files;
}

// ===========================================================================
// 初始化
// ===========================================================================
LRESULT CMainWnd::OnInitDialog(HWND /*wndFocus*/, LPARAM /*lInitParam*/)
{
    m_pTab = FindChildByName2<STabCtrlEx>(L"main_tab");
    m_pToolbar = FindChildByName(L"main_toolbar");
    m_pTxtPos = FindChildByName(L"txt_pos");
    m_pTxtSel = FindChildByName(L"txt_sel");
    m_pTxtLen = FindChildByName(L"txt_len");
    m_pTxtEnc = FindChildByName(L"txt_enc");
    m_pTxtEol = FindChildByName(L"txt_eol");
    m_pTxtLang = FindChildByName(L"txt_lang");
    m_pTxtMode = FindChildByName(L"txt_mode");
    m_pTxtZoom = FindChildByName(L"txt_zoom");
    m_pTxtCaption = FindChildByName(L"txt_caption");
    m_pBtnMax = FindChildByName(L"btn_max");
    m_pBtnRestore = FindChildByName(L"btn_restore");
    m_pCaption = FindChildByName(L"main_caption");
    m_pMenuBar = FindChildByName(L"main_menu");
    m_pBody = FindChildByName(L"main_body");
    m_pStatus = FindChildByName(L"status_bar");
    m_pBtnMin = FindChildByName(L"btn_min");
    m_pBtnClose = FindChildByName(L"btn_close");

    LoadConfig();
    ApplyChromeTheme();

    // 接受拖放文件（swinx 非 Windows 平台同样实现了 DragAcceptFiles/WM_DROPFILES）
    ::DragAcceptFiles(m_hWnd, TRUE);

#ifndef _WIN32
    // Segoe MDL2 Assets 是 Windows 内置字体，Linux/macOS 下这几个 PUA 码点
    // 会被渲染成 .notdef 方块。换成各平台字体都有的通用符号，并去掉专属字体。
    struct SBtnGlyph
    {
        const wchar_t *pszName;
        const wchar_t *pszText;
    };
    const SBtnGlyph arrGlyphs[] = {{L"btn_min", L"\u2212"},
                                   {L"btn_max", L"\u25A1"},
                                   {L"btn_restore", L"\u2753"},
                                   {L"btn_close", L"\u00D7"},
                                   // 标签栏右侧三个按钮（Segoe MDL2 PUA -> 通用符号）
                                   {L"tab_scroll_left", L"\u25C0"},
                                   {L"tab_scroll_right", L"\u25B6"},
                                   {L"tab_list_files", L"\u2630"}};
    for (size_t i = 0; i < sizeof(arrGlyphs) / sizeof(arrGlyphs[0]); i++)
    {
        if (SWindow *p = FindChildByName(arrGlyphs[i].pszName))
        {
            // 标签栏按钮原本 size:11，保留小字号避免溢出 22x26
            p->SetAttribute(L"font", i >= 4 ? L"size:12" : L"size:14");
            p->SetWindowText(arrGlyphs[i].pszText);
        }
    }
#endif

    // 命令行传入的文件优先打开（与 Notepad++ 一致）
    bool bOpenedFromCmdline = false;
    for (size_t i = 0; i < s_startupFiles.size(); i++)
    {
        if (OpenFile(s_startupFiles[i]))
            bOpenedFromCmdline = true;
    }
    s_startupFiles.clear();

    // 没有命令行文件时恢复上次会话；再没有就开一个空文档
    if (!bOpenedFromCmdline)
        LoadSession();
    if (m_docs.empty())
        NewDocument(L"", false, true);

    UpdateWindowTitle();
    UpdateStatusBar();
    UpdateCaptionButtons();
    return 0;
}

LRESULT CMainWnd::OnDropFiles(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    HDROP hDrop = reinterpret_cast<HDROP>(wParam);
    if (!hDrop)
        return 0;

    // 0xFFFFFFFF 作为索引返回文件总数（Windows 与 swinx 语义一致）
    const UINT nCount = ::DragQueryFileW(hDrop, 0xFFFFFFFF, NULL, 0);
    for (UINT i = 0; i < nCount; ++i)
    {
        const UINT nLen = ::DragQueryFileW(hDrop, i, NULL, 0);
        if (nLen == 0)
            continue;
        std::vector<wchar_t> buf(nLen + 1, 0);
        ::DragQueryFileW(hDrop, i, buf.data(), nLen + 1);
        std::wstring strPath(buf.data());

        // 目录不打开；只处理真实文件
        const DWORD dwAttr = ::GetFileAttributesW(strPath.c_str());
        if (dwAttr == INVALID_FILE_ATTRIBUTES || (dwAttr & FILE_ATTRIBUTE_DIRECTORY))
            continue;

        OpenFile(strPath);
    }
    ::DragFinish(hDrop);
    return 0;
}

void CMainWnd::OnDestroy()
{
    SetMsgHandled(FALSE);
}

void CMainWnd::OnSize(UINT nType, CSize size)
{
    // 防御：若窗口被原生最大化（外部 ShowWindow(SW_MAXIMIZE) / 系统手势 / 漏网的
    // 双击），无边框 SOUI 窗口的客户区会被推到任务栏后、状态栏被遮挡。不要在
    // WM_SIZE 回调里同步改窗口位置（重入易异常），投递延迟消息回到消息循环再纠正。
    // 不能加 !m_bMaximized 条件：即使已手动最大化，系统仍可能强行拉进 zoom 态。
    if (nType == SIZE_MAXIMIZED)
        PostMessage(WM_APP + 0x36);

    SetMsgHandled(FALSE); // 继续交给 SHostWnd 处理布局
    if (nType == SIZE_MAXIMIZED || nType == SIZE_RESTORED)
        UpdateCaptionButtons();
}

void CMainWnd::UpdateCaptionButtons()
{
    // 用自管状态，不用 IsZoomed()：手动最大化不进原生 zoom 态，IsZoomed() 恒 FALSE。
    if (m_pBtnMax)
        m_pBtnMax->SetVisible(!m_bMaximized);
    if (m_pBtnRestore)
        m_pBtnRestore->SetVisible(m_bMaximized);
}

// 拦截 WM_SYSCOMMAND 的 SC_MAXIMIZE/SC_RESTORE，改走手动最大化（不进原生 zoom 态）。
// 无边框 SOUI 窗口客户区 == 窗口矩形；原生最大化会把窗口放到“工作区 ± frame”，
// 使底部状态栏被任务栏遮挡。改为手动把窗口矩形设为工作区即可规避。
void CMainWnd::OnSysCommand(UINT nID, CPoint pt)
{
    // wParam 低 4 位由系统保留：SCaption 双击发的是 SC_MAXIMIZE|HTCAPTION 等，
    // 必须用 0xFFF0 取命令码，否则精确比较会漏掉而落到基类走原生最大化。
    const UINT nCmd = nID & 0xFFF0;
    if (nCmd == SC_MAXIMIZE)
    {
        // 标题栏无原生 NC 区，双击由 SCaption 处理；它靠 WS_MAXIMIZE 样式位判断状态，
        // 而手动最大化刻意不设该位 → 它每次都发 SC_MAXIMIZE。这里按自管状态 toggle，
        // 使双击与按钮行为一致。
        if (m_bMaximized)
            OnRestore();
        else
            OnMaximize();
        return;
    }
    // 最小化态的 SC_RESTORE 必须交回基类（OnRestore 只 SetWindowPos，不解除最小化）。
    if (nCmd == SC_RESTORE && m_bMaximized && !::IsIconic(GetHwnd()))
    {
        OnRestore();
        return;
    }
    SHostWnd::OnSysCommand(nID, pt);
}

// 延迟纠正“原生最大化”：此时已回到消息循环，可安全 ShowWindow/SetWindowPos。
LRESULT CMainWnd::OnDeferredFixMaximize(UINT, WPARAM, LPARAM)
{
    if (!::IsZoomed(GetHwnd()))
        return 0; // 已纠正（非 zoom）则直接返回，终止投递循环

    // 仅首次（还原态）保存真正的还原矩形；已在手动最大化时 rcNormalPosition 可能是
    // 工作区矩形，不能覆盖 m_rcRestore。
    if (!m_bMaximized)
    {
        WINDOWPLACEMENT wp = {sizeof(WINDOWPLACEMENT)};
        if (::GetWindowPlacement(GetHwnd(), &wp))
            m_rcRestore = wp.rcNormalPosition;
    }
    m_bMaximized = true;
    ::ShowWindow(GetHwnd(), SW_RESTORE); // 退出原生 zoom 态，否则 SetWindowPos 被忽略
    MaximizeToWorkArea();
    UpdateCaptionButtons();
    return 0;
}

// 切标签后把焦点交回当前编辑控件。每个标签页有自己的 SScintillaView，旧页被隐藏时
// 焦点会退回宿主/标签头；同时标签头在按下时会取鼠标捕获，捕获未清掉时滚轮也会发给它。
// 两件事都放到消息循环尾部做，确保晚于 SOUI 的事件订阅和鼠标处理。
LRESULT CMainWnd::OnDeferredFocusEditor(UINT, WPARAM, LPARAM)
{
    if (m_pTab)
        m_pTab->ReleaseCapture();
    CDocument *pDoc = GetCurDoc();
    CCodeEditorCtrl *pEditor = pDoc ? pDoc->GetEditor() : NULL;
    if (pEditor)
        pEditor->SetFocus();
    return 0;
}

void CMainWnd::MaximizeToWorkArea()
{
    HMONITOR hMon = ::MonitorFromWindow(GetHwnd(), MONITOR_DEFAULTTONEAREST);
    if (!hMon)
        return;
    MONITORINFO mi = {sizeof(MONITORINFO)};
    if (!::GetMonitorInfo(hMon, &mi))
        return;
    ::SetWindowPos(GetHwnd(), NULL, mi.rcWork.left, mi.rcWork.top,
                   mi.rcWork.right - mi.rcWork.left, mi.rcWork.bottom - mi.rcWork.top,
                   SWP_NOZORDER | SWP_NOACTIVATE);
}

void CMainWnd::OnMaximize()
{
    if (m_bMaximized)
        return;
    // 用 WINDOWPLACEMENT.rcNormalPosition 取还原矩形：若此刻恰处原生 zoom 态，
    // GetWindowRect 拿到的是被 frame 扩大的矩形，存下来会导致还原成满屏。
    WINDOWPLACEMENT wp = {sizeof(WINDOWPLACEMENT)};
    if (::GetWindowPlacement(GetHwnd(), &wp))
        m_rcRestore = wp.rcNormalPosition;
    else
    {
        CRect rc;
        ::GetWindowRect(GetHwnd(), &rc);
        m_rcRestore = rc;
    }
    m_bMaximized = true;
    MaximizeToWorkArea();
    UpdateCaptionButtons();
}

void CMainWnd::OnRestore()
{
    if (!m_bMaximized)
        return;
    m_bMaximized = false;
    ::SetWindowPos(GetHwnd(), NULL, m_rcRestore.left, m_rcRestore.top,
                   m_rcRestore.Width(), m_rcRestore.Height(),
                   SWP_NOZORDER | SWP_NOACTIVATE);
    UpdateCaptionButtons();
}

void CMainWnd::OnCommand(UINT uNotifyCode, int nID, HWND /*wndCtl*/)
{
    if (uNotifyCode == 0 && nID != 0)
    {
        ExecuteCommand(nID);
        return;
    }
    SetMsgHandled(FALSE); // 其它通知交给 SHostWnd 处理
}

void CMainWnd::OnMenuSelect(IEvtArgs *e)
{
    EventSelectMenu *e2 = sobj_cast<EventSelectMenu>(e);
    if (e2)
        ExecuteCommand((int)e2->nMenuId);

}

// 菜单即将弹出。下拉弹层的配色在 ApplyChromeTheme -> ApplyMenuThemeAll 里已随时下发，
// 无需在此重建；这里仿 HexEditor 在弹出前同步“显示工具栏 / 状态栏”的勾选态。
void CMainWnd::OnPopMenu(IEvtArgs * /*e*/)
{
    UpdateMenuStates();
}

// 菜单弹出前刷新勾选状态。view 菜单固定是第 3 项（0=文件 1=编辑 2=搜索 3=视图）。
void CMainWnd::UpdateMenuStates()
{
    SMenuBar *pBar = sobj_cast<SMenuBar>(m_pMenuBar);
    if (!pBar)
        return;
    SMenuEx *pViewMenu = pBar->GetMenuEx(3);
    if (!pViewMenu)
        return;

    const BOOL bToolbar = m_pToolbar && m_pToolbar->IsVisible(TRUE);
    pViewMenu->CheckMenuItem(CMD_VIEW_TOOLBAR,
                             MF_BYCOMMAND | (bToolbar ? MF_CHECKED : MF_UNCHECKED));

    const BOOL bStatus = m_pStatus && m_pStatus->IsVisible(TRUE);
    pViewMenu->CheckMenuItem(CMD_VIEW_STATUSBAR,
                             MF_BYCOMMAND | (bStatus ? MF_CHECKED : MF_UNCHECKED));
}

// SOUI 的 display 属性决定隐藏时是否继续占位；SetVisible 才是真正的显示开关。
void CMainWnd::OnToggleToolbar()
{
    if (!m_pToolbar)
        return;
    const BOOL bShow = !m_pToolbar->IsVisible(TRUE);
    m_pToolbar->SetAttribute(L"display", bShow ? L"1" : L"0");
    m_pToolbar->SetVisible(bShow, TRUE);
    UpdateMenuStates();
}

// 状态栏与工具栏同理：display=0 让隐藏状态栏时 vbox 不再保留 24px 空带。
void CMainWnd::OnToggleStatusBar()
{
    if (!m_pStatus)
        return;
    const BOOL bShow = !m_pStatus->IsVisible(TRUE);
    m_pStatus->SetAttribute(L"display", bShow ? L"1" : L"0");
    m_pStatus->SetVisible(bShow, TRUE);
    UpdateMenuStates();
}

void CMainWnd::OnToolBarCmd(IEvtArgs *e)
{
    EventToolBarCmd *e2 = sobj_cast<EventToolBarCmd>(e);
    if (e2)
        ExecuteCommand(e2->nCmdId);
}

void CMainWnd::OnTabSelChanged(IEvtArgs * /*e*/)
{
    UpdateWindowTitle();
    UpdateStatusBar();
    EnsureTabVisible(GetCurTabIndex());

    // STabCtrlHeaderBinder::TabSelChanged 会把焦点设到标签头，而且它的订阅顺序
    // 不保证在本处理器之前。延迟到消息循环再聚焦编辑器，确保切页后滚轮立即可用。
    PostMessage(WM_APP + 0x37);
}

// 文件标签右键菜单：命中哪个标签就弹出「关闭 <文件名>」，选它则关闭那个标签。
//
// 真鼠标右键走 SOUI 的 EventCtxMenu：SWindow::OnRButtonUp -> FireCtxMenu，
// e->pt 是【宿主客户区坐标】。HexEditor 就是这么做的，所以真鼠标能用。
// 注意：Windows 不会为真鼠标右键自动生成 WM_CONTEXTMENU 到本窗口——SOUI 宿主
// 的 OnMouseEvent 消费了 WM_RBUTTONUP；之前只绑 WM_CONTEXTMENU 时，用 SendMessage
// 模拟能过、真鼠标却弹不出菜单，就是这个原因。WM_CONTEXTMENU 仅作为兜底保留。
void CMainWnd::ShowTabContextMenu(CPoint ptClient)
{
    if (!m_pTab || m_docs.empty())
        return;

    CRect rcTab = m_pTab->GetWindowRect(); // SOUI 窗口矩形（宿主客户区系）
    const int xInTab = ptClient.x - rcTab.left;
    const int yInTab = ptClient.y - rcTab.top;
    const int nCount = m_pTab->GetItemCount();
    if (nCount <= 0 || xInTab < 0 || xInTab >= rcTab.Width() || yInTab < 0 || yInTab >= rcTab.Height())
        return; // 不在标签条上

    // 用 STabCtrlEx 暴露的 GetItemRectPublic 精确命中（已含滚动偏移，
    // 标签宽度随文字/DPI 变化；GetItemRect 在 STabCtrl 里是 protected）。
    STabCtrlEx *pTabEx = FindChildByName2<STabCtrlEx>(L"main_tab");
    if (!pTabEx)
        return;
    int nHit = -1;
    for (int i = 0; i < nCount && i < (int)m_docs.size(); i++)
    {
        CRect rcItem;
        if (pTabEx->GetItemRectPublic(i, rcItem) &&
            xInTab >= rcItem.left && xInTab < rcItem.right)
        {
            nHit = i;
            break;
        }
    }
    if (nHit < 0)
        return; // 落在标签条空白区，不弹菜单

    // 用 SOUI 自绘菜单 SMenuEx（swinx 非 Windows 平台不实现原生 TrackPopupMenu，
    // 且自绘菜单能跟随应用深/浅主题），而非原生 HMENU。
    SMenuEx *pMenu = new SMenuEx();
    if (!pMenu->LoadMenu(L"SMENU:menu_tabclose"))
    {
        pMenu->Release();
        return;
    }
    SStringT strText;
    strText.Format(I18n::T(L"关闭 %s"), m_docs[nHit]->GetFileName().c_str());
    pMenu->AppendMenu(MF_STRING | MF_ENABLED, 1, strText.c_str());
    ApplyMenuTheme(pMenu);

    CPoint ptScreen = ptClient;
    ::ClientToScreen(GetHwnd(), &ptScreen);
    const UINT uFlags = TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_LEFTALIGN;
    const int nCmd = static_cast<int>(pMenu->TrackPopupMenu(uFlags, ptScreen.x, ptScreen.y, GetHwnd(), GetScale()));
    pMenu->Release();
    if (nCmd == 1)
        CloseDocument(nHit, false); // 走正常关闭路径（含未保存询问）
}

void CMainWnd::OnTabCtxMenu(IEvtArgs *e)
{
    EventCtxMenu *pEvt = sobj_cast<EventCtxMenu>(e);
    if (!pEvt)
        return;
    ShowTabContextMenu(pEvt->pt); // e->pt 已是宿主客户区坐标
    pEvt->handled++;
}

LRESULT CMainWnd::OnContextMenu(UINT /*uMsg*/, WPARAM wParam, LPARAM lParam)
{
    if (!m_pTab || m_docs.empty() || lParam == -1)
    {
        SetMsgHandled(FALSE);
        return 0;
    }
    CPoint ptClient(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
    ::ScreenToClient(GetHwnd(), &ptClient);
    ShowTabContextMenu(ptClient);
    SetMsgHandled(TRUE);
    return 0;
}

// 标签栏空白区双击左键 -> 新建文档（模仿常见编辑器行为）。
// EventMouseClick::pt 是宿主客户区坐标；要转成 tabctrl 客户区坐标再做命中。
void CMainWnd::OnTabMouseClick(IEvtArgs *e)
{
    EventMouseClick *pEvt = sobj_cast<EventMouseClick>(e);
    if (!pEvt || pEvt->clickId != MOUSE_LBTN_DBCLICK || !m_pTab)
        return;

    STabCtrlEx *pTabEx = FindChildByName2<STabCtrlEx>(L"main_tab");
    if (!pTabEx)
        return;

    // SOUI 无 HWND 控件体系：EventMouseClick::pt、GetTitleRect()、HitTest()
    // 都用【宿主客户区坐标】，不要再减 tabctrl 的窗口原点（曾因此多减了 (1,97) 而失效）。
    CPoint pt = pEvt->pt;

    // 必须落在标签头（标题条）内，且不在任何标签页上 —— 即“空白区”
    CRect rcTitle = pTabEx->GetTitleRectPublic();
    int nHit = pTabEx->HitTestPublic(pt);
    if (!rcTitle.PtInRect(pt))
        return;
    if (nHit >= 0)
        return; // 点在某个标签上，交给 STabCtrl 自己的选择逻辑

    pEvt->handled++;
    ExecuteCommand(CMD_FILE_NEW);
}


// ===========================================================================
// 标签栏右侧三个按钮：◀ / ▶ 滚动标签、▾ 打开文件列表（照 HexEditor）
// ===========================================================================
int CMainWnd::TabStripContentWidth() const
{
    // 标签内容自然总宽（未裁剪）：GetItemRect 会裁剪溢出部分，不能用。
    if (!m_pTab)
        return 0;
    int cx = 0;
    for (int i = 0; i < m_pTab->GetItemCount(); i++)
        cx += m_pTab->MeasureTabWidthPublic(i);
    return cx;
}

void CMainWnd::EnsureTabVisible(int nIndex)
{
    // 照 HexEditor：新建/激活标签后，把目标标签完整滚入可视区。
    // 可视宽度取 GetTitleRectPublic().Width()（已扣掉右侧三个按钮的 66px），
    // 所以最后一个标签不会钻到按钮下面。
    if (!m_pTab || nIndex < 0 || nIndex >= m_pTab->GetItemCount())
        return;
    CRect rcTitle = m_pTab->GetTitleRectPublic();
    int cxVisible = rcTitle.Width();
    if (cxVisible < 100)
        return; // 布局尚未收敛，跳过本次避免算出错误大偏移

    // 自然坐标（不受 tabPos 裁剪影响）：前面各标签宽 + tabInterSize(2)。
    int nInter = 2 * m_pTab->GetScale() / 100;
    int xLeft = 0;
    for (int i = 0; i < nIndex; ++i)
        xLeft += m_pTab->MeasureTabWidthPublic(i) + nInter;
    int xRight = xLeft + m_pTab->MeasureTabWidthPublic(nIndex);

    int nOldPos = m_nTabPos;
    if (xRight + m_nTabPos > cxVisible)
    {
        // 右缘超出 → 整体左移，使标签右缘恰好贴住可视区右缘
        m_nTabPos = cxVisible - xRight;
        if (m_nTabPos > 0)
            m_nTabPos = 0;
    }
    else if (xLeft + m_nTabPos < 0)
    {
        // 左缘滚出 → 整体右移回来
        m_nTabPos = -xLeft;
        if (m_nTabPos > 0)
            m_nTabPos = 0;
    }
    if (m_nTabPos != nOldPos)
        SetTabPos(m_nTabPos);
}

void CMainWnd::SetTabPos(int nPos)
{
    m_nTabPos = nPos;
    if (!m_pTab)
        return;
    SStringW s;
    s.Format(L"%d", m_nTabPos);
    m_pTab->SetAttribute(L"tabPos", s.c_str());
    m_pTab->Invalidate();
}

void CMainWnd::OnTabScrollLeft()
{
    // ◀ = 查看左侧被遮挡的标签 → 内容向右移（tabPos 增大，趋 0）
    if (!m_pTab || m_docs.empty())
        return;
    int n = m_nTabPos + 120;
    SetTabPos(n > 0 ? 0 : n);
}

void CMainWnd::OnTabScrollRight()
{
    // ▶ = 查看右侧被遮挡的标签 → 内容向左移（tabPos 更负）
    if (!m_pTab || m_docs.empty())
        return;
    CRect rcTitle = m_pTab->GetTitleRectPublic();
    int cxTitle = rcTitle.Width();
    int cxContent = TabStripContentWidth();
    int nMaxLeft = cxContent > cxTitle ? cxTitle - cxContent : 0;
    int n = m_nTabPos - 120;
    SetTabPos(n < nMaxLeft ? nMaxLeft : n);
}

void CMainWnd::OnTabListFiles()
{
    // ▾ = 弹出当前打开的所有文件，点击项切换到对应标签
    if (m_docs.empty())
        return;
    SWindow *pBtn = FindChildByName2<SWindow>(L"tab_list_files");
    if (!pBtn)
        return;

    SMenuEx *pMenu = new SMenuEx();
    if (!pMenu->LoadMenu(L"SMENU:menu_tablist"))
    {
        pMenu->Release();
        return;
    }
    // 菜单项 id = 标签索引+1（0 留给“点菜单外取消”）；当前标签打勾
    const int nCur = GetCurTabIndex();
    for (size_t i = 0; i < m_docs.size(); i++)
    {
        UINT f = MF_STRING | MF_ENABLED;
        if ((int)i == nCur)
            f |= MF_CHECKED;
        pMenu->AppendMenu(f, (int)(i + 1), m_docs[i]->GetTabTitle().c_str());
    }
    ApplyMenuTheme(pMenu);

    CRect rcBtn = pBtn->GetWindowRect(); // 宿主客户区系
    CPoint pt(rcBtn.left, rcBtn.bottom);
    ::ClientToScreen(GetHwnd(), &pt);
    const int nCmd = static_cast<int>(pMenu->TrackPopupMenu(
        TPM_RETURNCMD | TPM_LEFTALIGN, pt.x, pt.y, GetHwnd(), GetScale()));
    pMenu->Release();
    if (nCmd >= 1 && nCmd <= (int)m_docs.size())
        m_pTab->SetCurSel(nCmd - 1);
}

void CMainWnd::OnClose()
{
    if (m_bClosing)
        return;
    if (!CloseAllDocuments(false))
        return;

    m_bClosing = true;
    SaveSession();
    SaveConfig();
    DestroyWindow();
}

// ===========================================================================
// IEditorHost
// ===========================================================================
void CMainWnd::OnEditorUpdateUI(CCodeEditorCtrl *pEditor)
{
    CDocument *pDoc = GetCurDoc();
    if (pDoc && pDoc->GetEditor() == pEditor)
        UpdateStatusBar();
}

void CMainWnd::OnEditorModified(CCodeEditorCtrl *pEditor)
{
    CDocument *pDoc = GetCurDoc();
    if (pDoc && pDoc->GetEditor() == pEditor)
    {
        UpdateTabTitle(pDoc);
        UpdateWindowTitle();
    }
}

void CMainWnd::OnEditorShortcut(CCodeEditorCtrl * /*pEditor*/, int nCmdId)
{
    ExecuteCommand(nCmdId);
}

// ===========================================================================
// 文档与标签页
// ===========================================================================
int CMainWnd::GetCurTabIndex() const
{
    return m_pTab ? m_pTab->GetCurSel() : -1;
}

CDocument *CMainWnd::GetCurDoc() const
{
    int nIndex = GetCurTabIndex();
    if (nIndex < 0 || nIndex >= (int)m_docs.size())
        return NULL;
    return m_docs[(size_t)nIndex];
}

CDocument *CMainWnd::NewDocument(const std::wstring &strPath, bool bLoadFile, bool bSelect)
{
    if (!m_pTab)
        return NULL;

    CDocument *pDoc = new CDocument();

    std::wstring strTitle;
    if (strPath.empty())
    {
        wchar_t szName[64] = {0};
        const int nSeq = m_nUntitledSeq++;
        swprintf(szName, 64, I18n::T(L"新建 %d"), nSeq);
        pDoc->SetUntitledName(szName);
        pDoc->SetUntitledSeq(nSeq);
        strTitle = szName;
    }
    else
    {
        // 标签标题只显示文件名
        const wchar_t *pszName = strPath.c_str();
        for (const wchar_t *p = strPath.c_str(); *p; ++p)
        {
            if (*p == L'\\' || *p == L'/')
                pszName = p + 1;
        }
        strTitle = pszName;
    }

    // 用 XML 模板创建标签页，页面里放一个 codeeditor 控件
    // 关键：page 必须用 vbox 布局，且 editor 用 weight=1 填满整页，
    // 否则 page 的默认布局会把无尺寸的 editor 摆成 0x0（内容在引擎里却看不到）。
    // sbWid=0：SPanel 不再为滚动条预留布局空间，滚动条由 CCodeEditorCtrl 自绘为浮层
    // （静止 6px 细条 / 悬停 14px 显箭头，不重排内容）。
    SStringW strXml;
    strXml.Format(L"<page title=\"%s\" layout=\"vbox\">"
                  L"<codeeditor name=\"editor\" size=\"-2,0\" weight=\"1\" sbSkin=\"_skin.sys.scrollbar\" "
                  L"sbWid=\"0\" sbArrowSize=\"0\" "
                  L"font=\"face:Consolas,size:15\" showLineNumber=\"1\"/>"
                  L"</page>",
                  EscapeXml(strTitle).c_str());

    int nIndex = m_pTab->InsertItem(strXml);
    if (nIndex < 0)
    {
        delete pDoc;
        return NULL;
    }

    STabPage *pPage = m_pTab->GetItem(nIndex);
    if (!pPage)
    {
        delete pDoc;
        return NULL;
    }

    CCodeEditorCtrl *pEditor = pPage->FindChildByName2<CCodeEditorCtrl>(L"editor");
    if (!pEditor)
    {
        delete pDoc;
        return NULL;
    }

    pEditor->SetHost(this);
    pDoc->SetEditor(pEditor);

    // 插入到与标签页一致的顺序位置
    if (nIndex >= (int)m_docs.size())
        m_docs.push_back(pDoc);
    else
        m_docs.insert(m_docs.begin() + nIndex, pDoc);

    if (bLoadFile)
    {
        std::wstring strError;
        if (!pDoc->LoadFromFile(strPath, strError))
        {
            SMessageBox(GetHwnd(), strError.c_str(), I18n::T(L"打开失败"), MB_OK | MB_ICONERROR);
        }
    }

    // 语言：按文件名推断
    int nLang = Lang::FindByFileName(pDoc->GetFileName().c_str());
    pDoc->SetLanguage(nLang);

    ApplyEditorOptions(pEditor);
    pEditor->ApplyTheme(m_nTheme);
    pEditor->ApplyLanguage(nLang);
    pEditor->SetEolMode(pDoc->GetEol());

    UpdateTabTitle(pDoc);

    if (bSelect)
    {
        m_pTab->SetCurSel(nIndex);
        EnsureTabVisible(nIndex);
        pEditor->SetFocus();
    }

    UpdateWindowTitle();
    UpdateStatusBar();
    return pDoc;
}

bool CMainWnd::OpenFile(const std::wstring &strPath)
{
    // 已经打开则直接切换
    for (size_t i = 0; i < m_docs.size(); i++)
    {
        if (_wcsicmp(m_docs[i]->GetPath().c_str(), strPath.c_str()) == 0)
        {
            m_pTab->SetCurSel((int)i);
            return true;
        }
    }
    return NewDocument(strPath, true, true) != NULL;
}

bool CMainWnd::SaveDocument(CDocument *pDoc, bool bSaveAs)
{
    if (!pDoc)
        return false;

    std::wstring strPath = pDoc->GetPath();
    if (bSaveAs || strPath.empty())
    {
        if (!PromptSaveFile(strPath, pDoc->GetFileName()))
            return false;
        pDoc->SetPath(strPath);
        // 文件扩展名可能变化，重新推断语言
        int nLang = Lang::FindByFileName(pDoc->GetFileName().c_str());
        if (nLang != pDoc->GetLanguage())
        {
            pDoc->SetLanguage(nLang);
            if (pDoc->GetEditor())
                pDoc->GetEditor()->ApplyLanguage(nLang);
        }
    }

    std::wstring strError;
    if (!pDoc->SaveToFile(strPath, strError))
    {
        SMessageBox(GetHwnd(), strError.c_str(), I18n::T(L"保存失败"), MB_OK | MB_ICONERROR);
        return false;
    }

    UpdateTabTitle(pDoc);
    UpdateWindowTitle();
    UpdateStatusBar();
    return true;
}

bool CMainWnd::CloseDocument(int nIndex, bool bForce)
{
    if (!m_pTab || nIndex < 0 || nIndex >= (int)m_docs.size())
        return true;

    CDocument *pDoc = m_docs[(size_t)nIndex];
    if (!bForce && pDoc->IsModified())
    {
        std::wstring strMsg = std::wstring(I18n::T(L"是否保存对 ")) + pDoc->GetFileName() +
                              I18n::T(L" 的修改？").c_str();
        INT_PTR nRet =
            SMessageBox(GetHwnd(), strMsg.c_str(), L"CodeEditor", MB_YESNOCANCEL | MB_ICONQUESTION);
        if (nRet == IDCANCEL)
            return false;
        if (nRet == IDYES)
        {
            if (!SaveDocument(pDoc, false))
                return false;
        }
    }

    m_pTab->RemoveItem(nIndex);
    m_docs.erase(m_docs.begin() + nIndex);
    delete pDoc;

    UpdateWindowTitle();
    UpdateStatusBar();
    return true;
}

bool CMainWnd::CloseAllDocuments(bool bForce)
{
    while (!m_docs.empty())
    {
        if (!CloseDocument((int)m_docs.size() - 1, bForce))
            return false;
    }
    return true;
}

void CMainWnd::UpdateTabTitle(CDocument *pDoc)
{
    if (!m_pTab || !pDoc)
        return;
    for (size_t i = 0; i < m_docs.size(); i++)
    {
        if (m_docs[i] == pDoc)
        {
            m_pTab->SetItemTitle((int)i, pDoc->GetTabTitle().c_str());
            break;
        }
    }
}

void CMainWnd::UpdateWindowTitle()
{
    CDocument *pDoc = GetCurDoc();
    std::wstring strTitle = L"CodeEditor";
    if (pDoc)
        strTitle = pDoc->GetWindowTitle() + L" - CodeEditor";
    if (m_pTxtCaption)
        m_pTxtCaption->SetWindowText(strTitle.c_str());
    ::SetWindowTextW(GetHwnd(), strTitle.c_str());
}

void CMainWnd::UpdateStatusBar()
{
    CDocument *pDoc = GetCurDoc();
    CCodeEditorCtrl *pEditor = pDoc ? pDoc->GetEditor() : NULL;
    if (!pEditor)
    {
        if (m_pTxtPos)
            m_pTxtPos->SetWindowText(L"");
        return;
    }

    wchar_t szBuf[128] = {0};

    swprintf(szBuf, 128, I18n::T(L"行 %d, 列 %d"), pEditor->GetCurrentLine(), pEditor->GetCurrentColumn());
    if (m_pTxtPos)
        m_pTxtPos->SetWindowText(szBuf);

    swprintf(szBuf, 128, I18n::T(L"选中 %d"), pEditor->GetSelectionLength());
    if (m_pTxtSel)
        m_pTxtSel->SetWindowText(szBuf);

    swprintf(szBuf, 128, I18n::T(L"长度 %d"), pEditor->GetTextLength());
    if (m_pTxtLen)
        m_pTxtLen->SetWindowText(szBuf);

    if (m_pTxtEnc)
        m_pTxtEnc->SetWindowText(Enc::GetName(pDoc->GetEncoding()));
    if (m_pTxtEol)
        m_pTxtEol->SetWindowText(Enc::GetEolName(pDoc->GetEol()));
    if (m_pTxtLang)
        m_pTxtLang->SetWindowText(I18n::T(Lang::Get(pDoc->GetLanguage())->pszName));
    if (m_pTxtMode)
        m_pTxtMode->SetWindowText(pEditor->IsOvertype() ? L"OVR" : L"INS");

    swprintf(szBuf, 128, L"%d%%", 100 + pEditor->GetZoom() * 10);
    if (m_pTxtZoom)
        m_pTxtZoom->SetWindowText(szBuf);
}

void CMainWnd::ApplyEditorOptions(CCodeEditorCtrl *pEditor)
{
    if (!pEditor)
        return;
    pEditor->SetShowLineNumber(m_bShowLineNumber);
    pEditor->SetWordWrap(m_bWordWrap);
    pEditor->SetShowWhitespace(m_bShowWhitespace);
    pEditor->SetShowIndentGuides(m_bIndentGuides);
    pEditor->SetHighlightCaretLine(m_bCaretLine);
    pEditor->SetFoldingEnabled(m_bFoldMargin);
    pEditor->SendEditor(SCI_SETTABWIDTH, (WPARAM)m_nTabWidth);
}

namespace
{
// COLORREF -> SOUI 属性用的 "#RRGGBB" 字符串
SStringW ChromeColor(COLORREF cr)
{
    SStringW str;
    str.Format(L"#%02X%02X%02X", GetRValue(cr), GetGValue(cr), GetBValue(cr));
    return str;
}
} // namespace

// 把当前配色下发给一个下拉菜单（递归到子菜单）。
// 只改已有窗口的属性，**不销毁、不重建**：
//   1. 条目背景皮肤是构造时从 root 的 itemSkin 拷贝的，但 SWindow 自己的 skin
//      属性可以在运行中改，改完 OnEraseBkgnd 立刻用新皮肤；
//   2. 文字色 / 勾选图标 / 子菜单箭头是绘制时现查的，改 root 上的属性即生效；
//   3. 菜单窗口是复用的（ShowMenu 每次都重新 CalcMenuSize + 重绘），
//      所以下次弹出时尺寸和配色都是新的。
// 反过来「销毁 + LoadMenu2」的做法不能用：重建出来的窗口是黑的（不再绘制），
// 在菜单显示期间重建还会把 SMenuBar::m_pNowMenu 卡死，菜单从此打不开。
void CMainWnd::ApplyMenuTheme(SMenuEx *pMenu)
{
    if (!pMenu)
        return;
    const STheme &th = Theme::Get(m_nTheme);
    const bool bDark = th.bDark;
    const SStringW strText = ChromeColor(th.chrome.crText);
    const SStringW strItemSkin = bDark ? L"skin_menu_dark" : L"_skin.sys.menu.skin";
    const SStringW strSepSkin  = bDark ? L"skin_menu_sep_dark" : L"_skin.sys.menu.sep";

    if (SWindow *pRoot = pMenu->GetRoot())
    {
        pRoot->SetAttribute(L"colorText", strText);
        pRoot->SetAttribute(L"colorBkgnd", bDark ? L"#252526" : L"#FFFFFF");
        pRoot->SetAttribute(L"checkSkin", bDark ? L"skin_menu_check_dark" : L"_skin.sys.menu.check");
        pRoot->SetAttribute(L"arrowSkin", bDark ? L"skin_menu_arrow_dark" : L"_skin.sys.menu.arrow");
        pRoot->Invalidate();
    }

    int nCount = pMenu->GetMenuItemCount();
    for (int i = 0; i < nCount; i++)
    {
        SMenuExItem *pItem = pMenu->GetMenuItem(i, FALSE);
        if (!pItem)
            continue;
        pItem->SetAttribute(L"skin", pItem->IsSeperator() ? strSepSkin : strItemSkin);
        pItem->SetAttribute(L"colorText", strText);
        pItem->Invalidate();
        if (SMenuEx *pSub = pItem->GetSubMenu())
            ApplyMenuTheme(pSub);
    }
}

// 所有主菜单下拉（GetMenuEx 越界返回 NULL，按索引遍历即可）
void CMainWnd::ApplyMenuThemeAll()
{
    SMenuBar *pMenuBar = sobj_cast<SMenuBar>(m_pMenuBar);
    if (!pMenuBar)
        return;
    for (DWORD i = 0; i < 16; i++)
    {
        SMenuEx *pMenu = pMenuBar->GetMenuEx(i);
        if (!pMenu)
            continue;
        ApplyMenuTheme(pMenu);
    }
}

void CMainWnd::ApplyChromeTheme()
{
    const STheme &th = Theme::Get(m_nTheme);
    const SChrome &c = th.chrome;
    const bool     bDark = th.bDark;

    const SStringW strWindow = ChromeColor(c.crWindow);
    const SStringW strContent = ChromeColor(c.crContent);
    const SStringW strText = ChromeColor(c.crText);
    const SStringW strDim = ChromeColor(c.crTextDim);

    // ---- 根窗口 + 内容区 ----
    if (SWindow *pRoot = GetRoot())
    {
        pRoot->SetAttribute(L"colorBkgnd", strWindow);
        pRoot->SetAttribute(L"colorBorder", ChromeColor(c.crBorder));
    }
    // 内容容器用窗口底色：编辑区/标签页的白色由 tabctrl 的 frameSkin 与编辑器自己负责，
    // 这样菜单栏、工具栏、标签栏的空白处才会露出灰色，而不是一片纯白。
    if (m_pBody)
        m_pBody->SetAttribute(L"colorBkgnd", strWindow);

    // ---- 标题栏 ----
    if (m_pCaption)
        m_pCaption->SetAttribute(L"colorBkgnd", strWindow);
    if (m_pTxtCaption)
        m_pTxtCaption->SetAttribute(L"colorText", strText);

    // ---- 菜单栏 + 下拉弹层 ----
    // 菜单栏自身颜色在此改；下拉弹层（SMenuEx）是复用的，只改属性不重建，
    // 配色由末尾 ApplyMenuThemeAll() 立即下发——无需重启，也无需等下次弹出。
    if (m_pMenuBar)
    {
        m_pMenuBar->SetAttribute(L"colorBkgnd", strWindow);
        for (SWindow *pChild = m_pMenuBar->GetWindow(GSW_FIRSTCHILD); pChild;
             pChild = pChild->GetWindow(GSW_NEXTSIBLING))
        {
            pChild->SetAttribute(L"colorText", strText);
        }
    }

    // ---- 工具栏（文字色 + 图标皮肤换浅色版）----
    if (m_pToolbar)
    {
        m_pToolbar->SetAttribute(L"colorText", strText);
        m_pToolbar->SetAttribute(L"colorBkgnd", strWindow);
        m_pToolbar->SetAttribute(L"iconSkin",
                                 bDark ? L"skin_tb_icons_dark" : L"skin_tb_icons");
    }

    // ---- 标签栏（文字色 + 标签/页面皮肤）----
    if (m_pTab)
    {
        m_pTab->SetAttribute(L"colorText", strText);
        m_pTab->SetAttribute(L"colorBkgnd", strWindow); // 标签右侧的空白
        m_pTab->SetAttribute(L"tabSkin", bDark ? L"skin_tab_dark" : L"_skin.sys.tab.header");
        m_pTab->SetAttribute(L"frameSkin",
                             bDark ? L"skin_tabpage_dark" : L"_skin.sys.tab.page");
    }

    // 标签栏右侧三个按钮（◀ ▶ ▾）随主题切换皮肤与文字色
    {
        const wchar_t *arrTabBtn[] = {L"tab_scroll_left", L"tab_scroll_right", L"tab_list_files"};
        for (int i = 0; i < 3; i++)
        {
            if (SWindow *btn = FindChildByName2<SWindow>(arrTabBtn[i]))
            {
                btn->SetAttribute(L"colorText", strText);
                btn->SetAttribute(L"skin",
                                  bDark ? L"skin_caption_btn_dark" : L"skin_caption_btn");
            }
        }
    }

    // ---- 状态栏 ----
    if (m_pStatus)
        m_pStatus->SetAttribute(L"colorBkgnd", strWindow);
    SWindow *arrDim[] = {m_pTxtPos, m_pTxtSel, m_pTxtLen, m_pTxtEnc,
                         m_pTxtEol, m_pTxtLang, m_pTxtMode, m_pTxtZoom};
    for (int i = 0; i < (int)(sizeof(arrDim) / sizeof(arrDim[0])); i++)
    {
        if (arrDim[i])
            arrDim[i]->SetAttribute(L"colorText", strDim);
    }

    // ---- 标题栏窗口按钮 ----
    // 按钮是 button + Segoe MDL2 字形，字形颜色靠 colorText 控制（不是图标皮肤），
    // 皮肤只负责 hover / 按下时的底色。
    const SStringW strBtnText = bDark ? SStringW(L"#D4D4D4") : SStringW(L"#3a3f45");
    if (m_pBtnMin)
    {
        m_pBtnMin->SetAttribute(L"colorText", strBtnText);
        m_pBtnMin->SetAttribute(L"skin",
                                bDark ? L"skin_caption_btn_dark" : L"skin_caption_btn");
    }
    if (m_pBtnMax)
    {
        m_pBtnMax->SetAttribute(L"colorText", strBtnText);
        m_pBtnMax->SetAttribute(L"skin",
                                bDark ? L"skin_caption_btn_dark" : L"skin_caption_btn");
    }
    if (m_pBtnRestore)
    {
        m_pBtnRestore->SetAttribute(L"colorText", strBtnText);
        m_pBtnRestore->SetAttribute(L"skin",
                                    bDark ? L"skin_caption_btn_dark" : L"skin_caption_btn");
    }
    if (m_pBtnClose)
    {
        m_pBtnClose->SetAttribute(L"colorText", strBtnText);
        m_pBtnClose->SetAttribute(L"skin",
                                  bDark ? L"skin_caption_close_dark" : L"skin_caption_close");
    }

    // ---- 下拉弹层（SMenuEx）----
    // 菜单窗口是复用的，只改属性不重建，所以这里可以立即下发：不用重启，也不用等下次弹出。
    ApplyMenuThemeAll();
}

void CMainWnd::ApplyThemeToAll()
{
    ApplyChromeTheme();
    for (size_t i = 0; i < m_docs.size(); i++)
    {
        CCodeEditorCtrl *pEditor = m_docs[i]->GetEditor();
        if (pEditor)
            pEditor->ApplyTheme(m_nTheme);
    }
    // 关于窗口是非模态复用的，切换主题时它可能仍开着，立即重刷。
    CAboutWnd::ApplyThemeIfOpen(Theme::Get(m_nTheme));
}

void CMainWnd::SyncDocLanguage(CDocument *pDoc)
{
    if (!pDoc || !pDoc->GetEditor())
        return;
    pDoc->GetEditor()->ApplyLanguage(pDoc->GetLanguage());
    UpdateStatusBar();
}

// ===========================================================================
// 文件对话框
// ===========================================================================
bool CMainWnd::PromptOpenFile(std::vector<std::wstring> &files)
{
    files.clear();
    CFileDialogEx dlg(TRUE, NULL, NULL,
                      OFN_HIDEREADONLY | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST, kOpenFilter,
                      GetHwnd());
    if (dlg.DoModal(GetHwnd()) != TRUE)
        return false;
    files.push_back(std::wstring(dlg.m_szFileName));
    return !files.empty();
}

bool CMainWnd::PromptSaveFile(std::wstring &strPath, const std::wstring &strInitName)
{
    CFileDialogEx dlg(FALSE, L"txt", strInitName.c_str(),
                      OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, kOpenFilter, GetHwnd());
    if (dlg.DoModal(GetHwnd()) != TRUE)
        return false;
    strPath = dlg.m_szFileName;
    return !strPath.empty();
}

// ===========================================================================
// 配置 / 会话
// ===========================================================================
void CMainWnd::LoadConfig()
{
    std::wstring strIni = GetIniPath();
    m_nTheme = ::GetPrivateProfileIntW(L"Editor", L"Theme", Theme::LIGHT, strIni.c_str());
    m_bShowLineNumber = ::GetPrivateProfileIntW(L"Editor", L"ShowLineNumber", 1, strIni.c_str()) != 0;
    m_bWordWrap = ::GetPrivateProfileIntW(L"Editor", L"WordWrap", 0, strIni.c_str()) != 0;
    m_bShowWhitespace = ::GetPrivateProfileIntW(L"Editor", L"ShowWhitespace", 0, strIni.c_str()) != 0;
    m_bIndentGuides = ::GetPrivateProfileIntW(L"Editor", L"IndentGuides", 0, strIni.c_str()) != 0;
    m_bCaretLine = ::GetPrivateProfileIntW(L"Editor", L"CaretLine", 1, strIni.c_str()) != 0;
    m_bFoldMargin = ::GetPrivateProfileIntW(L"Editor", L"FoldMargin", 1, strIni.c_str()) != 0;
    m_nTabWidth = ::GetPrivateProfileIntW(L"Editor", L"TabWidth", 4, strIni.c_str());
    if (m_nTabWidth < 1 || m_nTabWidth > 16)
        m_nTabWidth = 4;

    int nLeft = ::GetPrivateProfileIntW(L"Window", L"Left", -1, strIni.c_str());
    int nTop = ::GetPrivateProfileIntW(L"Window", L"Top", -1, strIni.c_str());
    int nWidth = ::GetPrivateProfileIntW(L"Window", L"Width", 0, strIni.c_str());
    int nHeight = ::GetPrivateProfileIntW(L"Window", L"Height", 0, strIni.c_str());

    if (nWidth > 400 && nHeight > 300 && nLeft > -10000 && nTop > -10000)
    {
        ::MoveWindow(GetHwnd(), nLeft, nTop, nWidth, nHeight, FALSE);
    }
    if (::GetPrivateProfileIntW(L"Window", L"Maximized", 0, strIni.c_str()) != 0)
        ::ShowWindow(GetHwnd(), SW_MAXIMIZE);
}

void CMainWnd::SaveConfig()
{
    std::wstring strIni = GetIniPath();

    wchar_t szBuf[64] = {0};
    swprintf(szBuf, 64, L"%d", m_nTheme);
    ::WritePrivateProfileStringW(L"Editor", L"Theme", szBuf, strIni.c_str());
    ::WritePrivateProfileStringW(L"Editor", L"ShowLineNumber", m_bShowLineNumber ? L"1" : L"0",
                                 strIni.c_str());
    ::WritePrivateProfileStringW(L"Editor", L"WordWrap", m_bWordWrap ? L"1" : L"0",
                                 strIni.c_str());
    ::WritePrivateProfileStringW(L"Editor", L"ShowWhitespace", m_bShowWhitespace ? L"1" : L"0",
                                 strIni.c_str());
    ::WritePrivateProfileStringW(L"Editor", L"IndentGuides", m_bIndentGuides ? L"1" : L"0",
                                 strIni.c_str());
    ::WritePrivateProfileStringW(L"Editor", L"CaretLine", m_bCaretLine ? L"1" : L"0",
                                 strIni.c_str());
    ::WritePrivateProfileStringW(L"Editor", L"FoldMargin", m_bFoldMargin ? L"1" : L"0",
                                 strIni.c_str());
    swprintf(szBuf, 64, L"%d", m_nTabWidth);
    ::WritePrivateProfileStringW(L"Editor", L"TabWidth", szBuf, strIni.c_str());

    WINDOWPLACEMENT wp;
    wp.length = sizeof(wp);
    if (::GetWindowPlacement(GetHwnd(), &wp))
    {
        RECT rc = wp.rcNormalPosition;
        swprintf(szBuf, 64, L"%d", rc.left);
        ::WritePrivateProfileStringW(L"Window", L"Left", szBuf, strIni.c_str());
        swprintf(szBuf, 64, L"%d", rc.top);
        ::WritePrivateProfileStringW(L"Window", L"Top", szBuf, strIni.c_str());
        swprintf(szBuf, 64, L"%d", rc.right - rc.left);
        ::WritePrivateProfileStringW(L"Window", L"Width", szBuf, strIni.c_str());
        swprintf(szBuf, 64, L"%d", rc.bottom - rc.top);
        ::WritePrivateProfileStringW(L"Window", L"Height", szBuf, strIni.c_str());
        ::WritePrivateProfileStringW(L"Window", L"Maximized",
                                     wp.showCmd == SW_SHOWMAXIMIZED ? L"1" : L"0", strIni.c_str());
    }
}

void CMainWnd::LoadSession()
{
    std::wstring strFile = GetSessionPath();
    HANDLE hFile = ::CreateFileW(strFile.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                                 FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE)
        return;

    DWORD dwSize = ::GetFileSize(hFile, NULL);
    if (dwSize == 0 || dwSize == INVALID_FILE_SIZE)
    {
        ::CloseHandle(hFile);
        return;
    }

    std::string buf;
    buf.resize(dwSize);
    DWORD dwRead = 0;
    ::ReadFile(hFile, &buf[0], dwSize, &dwRead, NULL);
    ::CloseHandle(hFile);
    buf.resize(dwRead);

    std::wstring strAll = Enc::Utf8ToWide(buf);
    size_t nPos = 0;
    while (nPos < strAll.size())
    {
        size_t nEnd = strAll.find(L'\n', nPos);
        if (nEnd == std::wstring::npos)
            nEnd = strAll.size();
        std::wstring strLine = strAll.substr(nPos, nEnd - nPos);
        while (!strLine.empty() && (strLine[strLine.size() - 1] == L'\r' ||
                                    strLine[strLine.size() - 1] == L' '))
            strLine.erase(strLine.size() - 1);
        if (!strLine.empty() && ::GetFileAttributesW(strLine.c_str()) != INVALID_FILE_ATTRIBUTES)
            OpenFile(strLine);
        nPos = nEnd + 1;
    }
}

void CMainWnd::SaveSession()
{
    std::wstring strAll;
    for (size_t i = 0; i < m_docs.size(); i++)
    {
        if (!m_docs[i]->GetPath().empty())
        {
            strAll += m_docs[i]->GetPath();
            strAll += L"\r\n";
        }
    }

    std::string utf8 = Enc::WideToUtf8(strAll);
    std::vector<char> data(utf8.begin(), utf8.end());
    Enc::WriteAllBytes(GetSessionPath().c_str(), data);
}

// 语言切换后刷新代码里 SetWindowText 设置的动态文本。
// UM_SETLANGUAGE 是 SHostMgr 用 PostMessage 异步广播的，必须等它处理完再刷新。
LRESULT CMainWnd::OnDeferredLangRefresh(UINT, WPARAM, LPARAM)
{
    // 未命名文档的“新建 N”是按当前语言动态生成的，必须逐个重设标签标题
    for (size_t i = 0; i < m_docs.size(); i++)
        UpdateTabTitle(m_docs[i]);
    UpdateWindowTitle();
    UpdateStatusBar();
    // 关于框若正开着，正文是 SetWindowText 设的，翻译器不会自动重译，需要手动重建
    CAboutWnd::RefreshLangIfOpen();
    return 0;
}

void CMainWnd::ResetFindParams()
{
    m_strFind.clear();
    m_strReplace.clear();
    m_bFindCase = false;
    m_bFindWhole = false;
    m_bFindRegex = false;
}

