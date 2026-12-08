//
// I18n - 中英文多语言支持（实现）
//
#include "I18n.h"

#include <SApp.h>
#include <helper/SHostMgr.h>
#include <xml/SXml.h>
#include <interface/STranslator-i.h>

#include <string>

namespace I18n
{
static int  g_lang = ZH;
static bool g_ready = false;

static std::wstring IniPath()
{
    wchar_t szModule[MAX_PATH * 2] = {0};
    ::GetModuleFileName(NULL, szModule, MAX_PATH * 2);
    std::wstring str = szModule;
    size_t nSlash = str.find_last_of(L"\\/");
    if (nSlash != std::wstring::npos)
        str = str.substr(0, nSlash);
#ifdef _WIN32
    return str + L"\\CodeEditor.ini";
#else
    return str + L"/CodeEditor.ini";
#endif
}

const wchar_t *ResId(int lang)
{
    return lang == EN ? L"lang:en" : L"lang:zh";
}

int LoadSaved()
{
    int n = (int)::GetPrivateProfileIntW(L"View", L"Language", ZH, IniPath().c_str());
    return n == EN ? EN : ZH;
}

void Save(int lang)
{
    ::WritePrivateProfileStringW(L"View", L"Language", lang == EN ? L"1" : L"0",
                                 IniPath().c_str());
}

int Current()
{
    return g_lang;
}

void Init(int lang)
{
    g_lang = (lang == EN) ? EN : ZH;
    g_ready = true;
}

SStringW T(const wchar_t *src)
{
    if (!src)
        return SStringW();
    if (!g_ready || !*src)
        return SStringW(src);
    SApplication *app = SApplication::getSingletonPtr();
    if (!app || !app->GetTranslator()) // translator.dll 未加载时退回原文
        return SStringW(src);
    return app->tr(SStringW(src), SStringW(L""));
}

bool SetLanguage(int lang)
{
    if (lang != EN)
        lang = ZH;

    SApplication *app = SApplication::getSingletonPtr();
    if (!app)
        return false;
    ITranslatorMgr *mgr = app->GetTranslator();
    if (!mgr)
        return false;

    SXmlDoc xml;
    if (!app->LoadXmlDocment(xml, ResId(lang)))
        return false;
    SXmlNode node = xml.root().child(L"language");

    SAutoRefPtr<ITranslator> tr;
    mgr->CreateTranslator(&tr);
    if (!tr)
        return false;
    tr->Load(&node, 1); // 1 = LD_XML

    wchar_t szName[TR_MAX_NAME_LEN] = {0};
    tr->GetName(szName);
    mgr->SetLanguage(szName); // 清掉其他语言的模块
    mgr->InstallTranslator(tr);

    g_lang = lang;
    Save(lang);

    // 广播给所有宿主（主窗口 / 查找 / 输入 / 关于），自动重译 XML 文本与提示。
    // 注意：这是 PostMessage 异步广播，调用方需要再投递一条延迟消息刷新动态文本。
    SHostMgr::getSingleton().DispatchMessage(UM_SETLANGUAGE);
    return true;
}
} // namespace I18n
