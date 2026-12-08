//
// CAboutWnd - 关于窗口（所有平台共用）
//
// Windows 原来用 MessageBoxIndirectW + MB_USERICON，但原生 MessageBox 只认
// 系统级深色模式，跟随不了编辑器自己的亮/暗主题；Linux/macOS 下 swinx 又
// 没有 MessageBoxIndirect。因此统一改成 SOUI 自绘窗口，图标走 skin_app_icon(SVG)。
// 头文件内联实现，避免新增 .cpp 触发 CMake 重新 configure。
//
#ifndef CODEEDITOR_ABOUT_WND_H
#define CODEEDITOR_ABOUT_WND_H

#include <souistd.h>
#include <control/SouiCtrls.h>
#include <core/SHostWnd.h>

#include <functional>
#include <string>

#include "Theme.h"

using namespace SOUI;

class CAboutWnd : public SHostWnd
{
  public:
    CAboutWnd()
        : SHostWnd(L"LAYOUT:XML_ABOUT")
    {
    }

    // 故意只 new、不 delete：SOUI 全局状态先于静态对象析构，static CAboutWnd
    // 会在进程退出时访问已销毁的 SOUI 对象而崩溃。
    static CAboutWnd *&InstancePtr()
    {
        static CAboutWnd *s_pAbout = nullptr;
        return s_pAbout;
    }

    static CAboutWnd &Instance()
    {
        CAboutWnd *&p = InstancePtr();
        if (!p)
            p = new CAboutWnd;
        return *p;
    }

    static void ApplyThemeIfOpen(const STheme &th)
    {
        if (CAboutWnd *p = InstancePtr())
        {
            if (::IsWindow(p->m_hWnd))
                p->ApplyTheme(th);
        }
    }

    // 正文是用 SetWindowText 设的动态文本，SOUI 翻译器不会自动重译它。
    // 记住“正文生成器”，语言切换后由 OnDeferredLangRefresh 调这里重建正文。
    void SetBodyBuilder(std::function<std::wstring()> fn)
    {
        m_fnBody = fn;
        RefreshBody();
    }
    static void RefreshLangIfOpen()
    {
        if (CAboutWnd *p = InstancePtr())
        {
            if (::IsWindow(p->m_hWnd))
                p->RefreshBody();
        }
    }

    void SetBodyText(const std::wstring &strText)
    {
        if (SWindow *p = FindChildByName(L"txt_body"))
            p->SetWindowText(strText.c_str());
    }

    void ApplyTheme(const STheme &th)
    {
        const bool bDark = th.bDark;
        const SStringW strCaption = Clr(th.chrome.crWindow);
        const SStringW strContent = Clr(th.chrome.crContent);
        const SStringW strBorder = Clr(th.chrome.crBorder);
        const SStringW strText = Clr(th.chrome.crText);
        const SStringW strDim = Clr(th.chrome.crTextDim);
        const SStringW strBtnSkin = bDark ? SStringW(L"skin_find_btn_dark") : SStringW(L"skin_find_btn");
        const SStringW strFrameSkin =
            bDark ? SStringW(L"skin_about_frame_dark") : SStringW(L"skin_about_frame");
        const SStringW strCloseSkin =
            bDark ? SStringW(L"skin_caption_close_dark") : SStringW(L"skin_caption_close");

        if (SWindow *p = FindChildByName(L"caption"))
            p->SetAttribute(L"colorBkgnd", strCaption);
        if (SWindow *p = FindChildByName(L"content"))
            p->SetAttribute(L"colorBkgnd", strContent);
        if (SWindow *p = GetRoot())
        {
            // root 的 4px margin 由 ncskin 画边框+阴影，客户区仍是主题内容色。
            p->SetAttribute(L"colorBkgnd", strContent);
            p->SetAttribute(L"colorBorder", strBorder);
            p->SetAttribute(L"ncskin", strFrameSkin);
        }

        const wchar_t *arrHr[] = {L"hr0", L"hr1"};
        for (int i = 0; i < (int)(sizeof(arrHr) / sizeof(arrHr[0])); i++)
            if (SWindow *p = FindChildByName(arrHr[i]))
                p->SetAttribute(L"colorLine", strBorder);

        if (SWindow *p = FindChildByName(L"txt_title"))
            p->SetAttribute(L"colorText", strText);
        if (SWindow *p = FindChildByName(L"txt_name"))
            p->SetAttribute(L"colorText", strText);
        if (SWindow *p = FindChildByName(L"txt_sub"))
            p->SetAttribute(L"colorText", strDim);
        if (SWindow *p = FindChildByName(L"txt_body"))
            p->SetAttribute(L"colorText", strText);
        if (SWindow *p = FindChildByName(L"btn_ok"))
        {
            p->SetAttribute(L"skin", strBtnSkin);
            p->SetAttribute(L"colorText", strText);
        }
        if (SWindow *p = FindChildByName(L"btn_close"))
        {
            p->SetAttribute(L"skin", strCloseSkin);
            p->SetAttribute(L"colorText", strText);
        }
        if (SWindow *p = GetRoot())
            p->Invalidate();
    }

    void ShowCentered(HWND hParent)
    {
        RECT rcP, rc;
        ::GetWindowRect(hParent, &rcP);
        ::GetWindowRect(m_hWnd, &rc);
        int w = rc.right - rc.left;
        int h = rc.bottom - rc.top;
        int x = rcP.left + ((rcP.right - rcP.left) - w) / 2;
        int y = rcP.top + ((rcP.bottom - rcP.top) - h) / 2;
        ::SetWindowPos(m_hWnd, HWND_TOP, x, y, 0, 0, SWP_NOSIZE | SWP_SHOWWINDOW);
        ::SetForegroundWindow(m_hWnd);
        if (SWindow *p = FindChildByName(L"btn_ok"))
            p->SetFocus();
    }

  protected:
    void OnBtnClose()
    {
        ShowWindow(SW_HIDE);
    }
    void OnClose()
    {
        ShowWindow(SW_HIDE);
    }
    void OnOk()
    {
        ShowWindow(SW_HIDE);
    }

    BEGIN_MSG_MAP_EX(CAboutWnd)
    MSG_WM_CLOSE(OnClose)
    CHAIN_MSG_MAP(SHostWnd)
    END_MSG_MAP()

    EVENT_MAP_BEGIN()
    EVENT_NAME_COMMAND(L"btn_close", OnBtnClose)
    EVENT_NAME_COMMAND(L"btn_ok", OnOk)
    EVENT_MAP_END2(SHostWnd)

  private:
    void RefreshBody()
    {
        if (m_fnBody)
            SetBodyText(m_fnBody());
    }

    static SStringW Clr(COLORREF cr)
    {
        SStringW s;
        s.Format(L"#%02X%02X%02X", GetRValue(cr), GetGValue(cr), GetBValue(cr));
        return s;
    }

    std::function<std::wstring()> m_fnBody;
};

#endif // CODEEDITOR_ABOUT_WND_H
