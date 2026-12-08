// CodeEditor.cpp : 程序入口（Windows / Linux / macOS）
//
#include "stdafx.h"

#include <SAppCfg.h>

#include <shellapi.h>
#include <vector>

#include "CodeEditorCtrl.h"
#include "I18n.h"
#include "LexerReg.h"
#include "MainWnd.h"
#include "TabCtrlEx.h"

#ifndef _WIN32
#include <unistd.h> // access()

// swinx 没有 CommandLineToArgvW；main() 的 argv 是 UTF-8 窄字符，
// 内部 TCHAR 在 Linux/macOS 是 4 字节 wchar_t (UTF-32)。
// 这里手写 UTF-8 -> UTF-32，不依赖进程 locale，中文路径不丢。
static std::wstring Utf8ToWide(const char *s)
{
    std::wstring out;
    if (!s)
        return out;
    const unsigned char *p = (const unsigned char *)s;
    while (*p)
    {
        unsigned char c = *p;
        unsigned int  cp;
        int           need;
        if (c < 0x80)
        {
            cp = c;
            need = 0;
        }
        else if ((c & 0xE0) == 0xC0)
        {
            cp = c & 0x1F;
            need = 1;
        }
        else if ((c & 0xF0) == 0xE0)
        {
            cp = c & 0x0F;
            need = 2;
        }
        else if ((c & 0xF8) == 0xF0)
        {
            cp = c & 0x07;
            need = 3;
        }
        else
        {
            ++p;
            continue; // 非法前导字节
        }
        int k = 0;
        for (; k < need; ++k)
            if ((p[k + 1] & 0xC0) != 0x80)
                break;
        if (k < need)
        {
            ++p;
            continue; // 序列不完整
        }
        ++p;
        for (k = 0; k < need; ++k)
        {
            cp = (cp << 6) | (*p & 0x3F);
            ++p;
        }
        out.push_back((wchar_t)cp);
    }
    return out;
}

static std::vector<std::wstring> g_cmdFiles;
#endif // !_WIN32

namespace
{
SStringT GetExeDir()
{
    TCHAR szModule[MAX_PATH * 2] = {0};
    ::GetModuleFileName(NULL, szModule, MAX_PATH * 2);
    SStringT strPath = szModule;
    int nSlash = strPath.ReverseFind(_T('\\'));
    if (nSlash < 0)
        nSlash = strPath.ReverseFind(_T('/'));
    if (nSlash >= 0)
        strPath = strPath.Left(nSlash);
    return strPath;
}
} // namespace

int WINAPI _tWinMain(HINSTANCE hInstance, HINSTANCE /*hPrevInstance*/, LPTSTR /*lpCmdLine*/,
                     int /*nCmdShow*/)
{
    HRESULT hRes = ::OleInitialize(NULL);
    SASSERT(SUCCEEDED(hRes));

    int nRet = 0;

    SApplication app(hInstance);
    SAppCfg      cfg;

    SStringT strDir = GetExeDir();
    const int nLang = I18n::LoadSaved(); // 0=中文，1=英文
#ifdef _WIN32
    // Windows：系统资源由 soui-sys-resource.dll 提供（与 exe 同目录）
    const SStringT strSysRes = strDir + _T("\\soui-sys-resource.dll");
    const SStringT strAppRes = strDir + _T("\\uires");
#else
    // 其他平台：系统资源用 zip；路径分隔符用 '/'
    const SStringT strSysRes = strDir + _T("/soui-sys-resource.zip");
    const SStringT strAppRes = strDir + _T("/uires");
#endif
    cfg.SetRender(Render_Skia)
        .SetImgDecoder(ImgDecoder_Stb)
        .SetAppDir(strDir)
        .SetLog(FALSE)
#ifdef _WIN32
        .SetSysResPeFile(strSysRes)
#else
        .SetSysResZip(strSysRes)
#endif
        .SetAppResFile(strAppRes)
        .EnableMultiLang(I18n::ResId(nLang)); // 建立翻译器并加载初始语言

    if (!cfg.DoConfig(&app))
    {
#ifdef _WIN32
        ::MessageBoxW(NULL, L"SOUI 初始化失败：无法加载系统资源。", L"CodeEditor",
                      MB_OK | MB_ICONERROR);
#endif
        ::OleUninitialize();
        return -1;
    }

    // 翻译器已就绪，之后 I18n::T() 才能安全调用
    I18n::Init(nLang);

    // 注册 SOUI4 未内置的 Scintilla lexer（必须在创建编辑器之前）
    RegisterExtraLexers();

    // 注册自定义控件，XML 里的 <codeeditor> / <tabctrl_ex> 才能被创建
    app.RegisterWindowClass<CCodeEditorCtrl>();
    app.RegisterWindowClass<STabCtrlEx>();

    // 命令行参数：把存在的文件都打开（CodeEditor.exe a.cpp b.py ...）
    {
        std::vector<std::wstring> files;
#ifdef _WIN32
        int nArgc = 0;
        LPWSTR *ppArgv = ::CommandLineToArgvW(::GetCommandLineW(), &nArgc);
        for (int i = 1; i < nArgc; i++)
        {
            if (::GetFileAttributesW(ppArgv[i]) == INVALID_FILE_ATTRIBUTES)
                continue;
            files.push_back(ppArgv[i]);
        }
        if (ppArgv)
            ::LocalFree(ppArgv);
#else
        // argv 已在 main() 里过滤掉不存在的文件并转成宽字符
        files = g_cmdFiles;
#endif
        CMainWnd::SetStartupFiles(files);
    }

    {
        CMainWnd wndMain;
        wndMain.Create(::GetActiveWindow(), 0, 0, 1120, 720);
        wndMain.GetNative()->SendMessage(WM_INITDIALOG);
        wndMain.CenterWindow();
        wndMain.ShowWindow(SW_SHOWNORMAL);

        nRet = app.Run(wndMain.m_hWnd);
    }

    ::OleUninitialize();
    return nRet;
}

#if !defined(_WIN32) || defined(__MINGW32__)
int main(int argc, char **argv)
{
#if !defined(_WIN32)
    for (int i = 1; i < argc; i++)
    {
        if (::access(argv[i], F_OK) != 0)
            continue;
        g_cmdFiles.push_back(Utf8ToWide(argv[i]));
    }
#else
    (void)argc;
    (void)argv;
#endif
    HINSTANCE hInst = GetModuleHandle(NULL);
    return _tWinMain(hInst, 0, NULL, SW_SHOWNORMAL);
}
#endif // _WIN32
