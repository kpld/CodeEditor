#pragma once

#include "stdafx.h"

#include <string>
#include <vector>

#include "CodeEditorCtrl.h"
#include "Document.h"
#include "TabCtrlEx.h"
#include "ids.h"

class CFindReplaceDlg;

/**
 * @class CMainWnd
 * @brief 主窗口：菜单栏 + 工具栏 + 标签页 + 状态栏，模仿 Notepad++ 的布局。
 */
class CMainWnd : public SHostWnd, public IEditorHost
{
  public:
    CMainWnd();
    virtual ~CMainWnd();

    // 统一命令入口（菜单 / 工具栏 / 快捷键都汇到这里）
    void ExecuteCommand(int nCmdId);

    // 命令行传入的文件（必须在 Create 之前调用）
    static void SetStartupFiles(const std::vector<std::wstring> &files);

    // ---- IEditorHost ----
    void OnEditorUpdateUI(CCodeEditorCtrl *pEditor) OVERRIDE;
    void OnEditorModified(CCodeEditorCtrl *pEditor) OVERRIDE;
    void OnEditorShortcut(CCodeEditorCtrl *pEditor, int nCmdId) OVERRIDE;

    // ---- 供查找替换对话框调用 ----
    void ShowFindReplace(bool bReplace);
    void SetFindParams(const std::wstring &strFind, const std::wstring &strReplace, bool bCase,
                       bool bWhole, bool bRegex);
    bool DoFindNext(bool bForward);
    void DoReplace(bool bAll);

    CDocument *GetCurDoc() const;

  protected:
    // ---- 原生窗口消息 ----
    LRESULT OnInitDialog(HWND wndFocus, LPARAM lInitParam);
    LRESULT OnDeferredLangRefresh(UINT uMsg, WPARAM wParam, LPARAM lParam);
    LRESULT OnDropFiles(UINT uMsg, WPARAM wParam, LPARAM lParam); // 拖放文件打开
    LRESULT OnContextMenu(UINT uMsg, WPARAM wParam, LPARAM lParam); // 标签右键菜单（WM_CONTEXTMENU 兜底）
    void ShowTabContextMenu(CPoint ptClient); // ptClient = 宿主客户区坐标
    LRESULT OnDeferredFixMaximize(UINT uMsg, WPARAM wParam, LPARAM lParam); // 纠正原生最大化
    LRESULT OnDeferredFocusEditor(UINT uMsg, WPARAM wParam, LPARAM lParam); // 切标签后编辑器聚焦
    void    OnSysCommand(UINT nID, CPoint pt); // 拦截 SC_MAXIMIZE/SC_RESTORE
    void    OnClose();
    void    OnDestroy();
    void    OnSize(UINT nType, CSize size);
    void    OnCommand(UINT uNotifyCode, int nID, HWND wndCtl);

    BEGIN_MSG_MAP_EX(CMainWnd)
        MSG_WM_INITDIALOG(OnInitDialog)
        MSG_WM_CLOSE(OnClose)
        MSG_WM_DESTROY(OnDestroy)
        MSG_WM_SIZE(OnSize)
        MSG_WM_COMMAND(OnCommand)
        MSG_WM_SYSCOMMAND(OnSysCommand)
        MESSAGE_HANDLER_EX(WM_APP + 0x35, OnDeferredLangRefresh)
        MESSAGE_HANDLER_EX(WM_APP + 0x36, OnDeferredFixMaximize)
        MESSAGE_HANDLER_EX(WM_APP + 0x37, OnDeferredFocusEditor)
        MESSAGE_HANDLER_EX(WM_DROPFILES, OnDropFiles)
        MESSAGE_HANDLER_EX(WM_CONTEXTMENU, OnContextMenu)
            CHAIN_MSG_MAP(SHostWnd)
    END_MSG_MAP()

    // ---- SOUI 控件事件 ----
    EVENT_MAP_BEGIN()
        EVENT_ID_HANDLER(IDC_MENUBAR, EventSelectMenu::EventID, OnMenuSelect)
        EVENT_ID_HANDLER(IDC_MENUBAR, EventPopMenu::EventID, OnPopMenu)
        EVENT_ID_HANDLER(IDC_TOOLBAR, EventToolBarCmd::EventID, OnToolBarCmd)
        EVENT_ID_HANDLER(IDC_TABCTRL, EventTabSelChanged::EventID, OnTabSelChanged)
        EVENT_NAME_HANDLER(L"main_tab", EventCtxMenu::EventID, OnTabCtxMenu)
        EVENT_ID_HANDLER(IDC_TABCTRL, EventMouseClick::EventID, OnTabMouseClick)
        EVENT_NAME_COMMAND(L"tab_scroll_left", OnTabScrollLeft)
        EVENT_NAME_COMMAND(L"tab_scroll_right", OnTabScrollRight)
        EVENT_NAME_COMMAND(L"tab_list_files", OnTabListFiles)
        EVENT_ID_COMMAND(IDC_BTN_MIN, OnBtnMin)
        EVENT_ID_COMMAND(IDC_BTN_MAX, OnBtnMax)
        EVENT_ID_COMMAND(IDC_BTN_RESTORE, OnBtnRestore)
        EVENT_ID_COMMAND(IDC_BTN_CLOSE, OnBtnClose)
    EVENT_MAP_END2(SHostWnd)

    void OnMenuSelect(IEvtArgs *e);
    void OnPopMenu(IEvtArgs *e); // 菜单即将弹出
    void UpdateMenuStates();     // 菜单弹出前刷新勾选状态（仿 HexEditor）
    void OnToggleToolbar();      // 视图：显示 / 隐藏工具栏
    void OnToggleStatusBar();    // 视图：显示 / 隐藏状态栏
    void OnToolBarCmd(IEvtArgs *e);
    void OnTabSelChanged(IEvtArgs *e);
    void OnTabCtxMenu(IEvtArgs *e); // 文件标签右键菜单（真鼠标走这条）
    void OnTabMouseClick(IEvtArgs *e); // 标签栏空白区双击 -> 新建文档
    void OnTabScrollLeft();   // ◀ 标签整体右移（看左侧被遮挡的标签）
    void OnTabScrollRight();  // ▶ 标签整体左移（看右侧被遮挡的标签）
    void OnTabListFiles();    // ▾ 弹出所有打开文件列表菜单
    int  TabStripContentWidth() const; // 标签内容自然总宽
    void EnsureTabVisible(int nIndex); // 新建/激活标签时自动滚入可视区
    void SetTabPos(int nPos);          // 设置 tabPos 属性并刷新
    void OnBtnMin()
    {
        GetNative()->SendMessage(WM_SYSCOMMAND, SC_MINIMIZE, 0);
    }
    void OnBtnMax()
    {
        OnMaximize();
    }
    void OnBtnRestore()
    {
        OnRestore();
    }
    void OnMaximize(); // 手动最大化到当前显示器工作区（不进原生 zoom 态）
    void OnRestore();
    void MaximizeToWorkArea();
    bool IsMaximized() const { return m_bMaximized; }
    void OnBtnClose()
    {
        OnClose();
    }

    // ---- 文档 / 标签页 ----
    int        GetCurTabIndex() const;
    CDocument *NewDocument(const std::wstring &strPath, bool bLoadFile, bool bSelect);
    bool       OpenFile(const std::wstring &strPath);
    bool       SaveDocument(CDocument *pDoc, bool bSaveAs);
    bool       CloseDocument(int nIndex, bool bForce);
    bool       CloseAllDocuments(bool bForce);
    void       UpdateTabTitle(CDocument *pDoc);
    void       UpdateWindowTitle();
    void       UpdateStatusBar();
    void       UpdateCaptionButtons();
    void       SyncDocLanguage(CDocument *pDoc);
    void       ApplyEditorOptions(CCodeEditorCtrl *pEditor);
    void       ApplyThemeToAll();
    void       ApplyChromeTheme(); // 标题栏/菜单栏/工具栏/标签栏/状态栏跟随配色
    void       ApplyMenuTheme(SMenuEx *pMenu);    // 把当前配色下发给一个下拉菜单（含子菜单）
    void       ApplyMenuThemeAll();               // 所有主菜单下拉

    // ---- 文件对话框 ----
    bool PromptOpenFile(std::vector<std::wstring> &files);
    bool PromptSaveFile(std::wstring &strPath, const std::wstring &strInitName);

    // ---- 配置 / 会话 ----
    void LoadConfig();
    void SaveConfig();
    void LoadSession();
    void SaveSession();
    void ResetFindParams();

  private:
    STabCtrlEx *m_pTab;
    int m_nTabPos = 0; // 标签条偏移（px，0=最左，负=向左滚出）
    SWindow  *m_pToolbar;
    SWindow  *m_pTxtPos;
    SWindow  *m_pTxtSel;
    SWindow  *m_pTxtLen;
    SWindow  *m_pTxtEnc;
    SWindow  *m_pTxtEol;
    SWindow  *m_pTxtLang;
    SWindow  *m_pTxtMode;
    SWindow  *m_pTxtZoom;
    SWindow  *m_pTxtCaption;
    SWindow  *m_pBtnMax;
    SWindow  *m_pBtnRestore;
    // 外框配色用
    SWindow  *m_pCaption;
    SWindow  *m_pMenuBar;
    SWindow  *m_pBody;
    SWindow  *m_pStatus;
    SWindow  *m_pBtnMin;
    SWindow  *m_pBtnClose;

    std::vector<CDocument *> m_docs;
    int                      m_nUntitledSeq;
    int                      m_nTheme;

    // 手动最大化状态（Create 期间 WM_SIZE 早于 OnInitDialog，必须就地初始化）
    bool  m_bMaximized = false;
    CRect m_rcRestore; // 最大化前的窗口矩形

    // 编辑器选项
    bool m_bShowLineNumber;
    bool m_bWordWrap;
    bool m_bShowWhitespace;
    bool m_bIndentGuides;
    bool m_bCaretLine;
    bool m_bFoldMargin;
    int  m_nTabWidth;

    // 查找/替换参数（跨次记忆）
    std::wstring m_strFind;
    std::wstring m_strReplace;
    bool         m_bFindCase;
    bool         m_bFindWhole;
    bool         m_bFindRegex;

    CFindReplaceDlg *m_pFindDlg;
    bool             m_bClosing;

    static std::vector<std::wstring> s_startupFiles;
};
