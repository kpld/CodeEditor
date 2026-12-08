#include "stdafx.h"
#include "CodeEditorCtrl.h"

#include <Scintilla.h>
#include <SciLexer.h> // SCLEX_NULL 等 lexer 编号（Scintilla.h 不含）

#include <stdio.h>
#include <string.h>

#include "EncodingUtil.h"
#include "Theme.h"
#include "ids.h"

#define EDITOR_TAB_WIDTH 4

// 边距分配：0 号留空、1 号行号、2 号折叠栏
#define FOLD_MARGIN 2

CCodeEditorCtrl::CCodeEditorCtrl()
    : m_pHost(NULL)
    , m_nLang(0)
    , m_nTheme(Theme::LIGHT)
    , m_bLineNumber(true)
    , m_bWordWrap(false)
    , m_bShowWhitespace(false)
    , m_bShowIndentGuides(false)
    , m_bCaretLine(true)
    , m_bFolding(true)
    , m_bInAutoIndent(false)
    , m_nLastLineCount(0)
    , m_bLastModified(false)
{
}

CCodeEditorCtrl::~CCodeEditorCtrl()
{
}

// ===========================================================================
// 语言 / 配色
// ===========================================================================
void CCodeEditorCtrl::ApplyLanguage(int nLang)
{
    if (!m_sci)
        return;
    if (nLang < 0 || nLang >= Lang::GetCount())
        nLang = Lang::GetTextIndex();
    m_nLang = nLang;

    const SLangDef *pDef = Lang::Get(nLang);

    if (!pDef->pszLexer)
    {
        SendEditor(SCI_SETLEXER, SCLEX_NULL, 0);
    }
    else
    {
        // 多数 lexer 的样式号在 5 bit 内，统一按 5 bit 配置，避免样式被截断
        if ((int)SendEditor(SCI_GETSTYLEBITS) < 5)
            SendEditor(SCI_SETSTYLEBITS, 5, 0);
        SendEditor(SCI_SETLEXERLANGUAGE, 0, (LPARAM)pDef->pszLexer);
    }

    for (int i = 0; i < 9; i++)
    {
        const char *pszWords = pDef->pszKeywords[i];
        SendEditor(SCI_SETKEYWORDS, (WPARAM)i, (LPARAM)(pszWords ? pszWords : ""));
    }

    // 打开 lexer 的语法折叠：属性必须在 COLOURISE 之前设置，
    // 因为折叠层级是在着色过程中顺带算出来的。
    SendEditor(SCI_SETPROPERTY, (WPARAM) "fold", (LPARAM) "1");
    SendEditor(SCI_SETPROPERTY, (WPARAM) "fold.comment", (LPARAM) "1");
    SendEditor(SCI_SETPROPERTY, (WPARAM) "fold.preprocessor", (LPARAM) "1");
    SendEditor(SCI_SETPROPERTY, (WPARAM) "fold.at.else", (LPARAM) "1");

    ApplyAllStyles();

    // 让新样式立即生效
    SendEditor(SCI_COLOURISE, 0, -1);
}

void CCodeEditorCtrl::ApplyTheme(int nTheme)
{
    if (nTheme < 0 || nTheme >= Theme::GetCount())
        nTheme = Theme::LIGHT;
    m_nTheme = nTheme;
    // 滚动条皮肤跟随主题：SScintillaView 是 SPanel 派生，用的是 SOUI 皮肤滚动条
    //（不是 Scintilla 自绘），深色下必须换成深色皮肤，否则会是刺眼的浅色。
    SetAttribute(L"sbSkin", Theme::Get(nTheme).bDark ? SStringW(L"skin_sb_dark")
                                                     : SStringW(L"_skin.sys.scrollbar"));
    ApplyAllStyles();
}

void CCodeEditorCtrl::ApplyAllStyles()
{
    if (!m_sci)
        return;

    const STheme &th = Theme::Get(m_nTheme);
    const SLangDef *pDef = Lang::Get(m_nLang);

    // 1) 默认样式 -> 清空所有样式（保留 STYLE_DEFAULT 的字体）
    SendEditor(SCI_STYLESETFORE, STYLE_DEFAULT, th.crDefault);
    SendEditor(SCI_STYLESETBACK, STYLE_DEFAULT, th.crBack);
    SendEditor(SCI_STYLECLEARALL, 0, 0);

    // 2) 所有样式统一背景色，避免个别样式残留白底
    for (int i = 0; i < 128; i++)
        SendEditor(SCI_STYLESETBACK, (WPARAM)i, th.crBack);

    // 3) 按语言样式表着色
    for (int i = 0; i < pDef->nStyleCount; i++)
    {
        const SLangStyle &st = pDef->pStyles[i];
        SendEditor(SCI_STYLESETFORE, (WPARAM)st.nStyle, th.crRole[st.eRole]);
        SendEditor(SCI_STYLESETBOLD, (WPARAM)st.nStyle, st.bBold ? 1 : 0);
        SendEditor(SCI_STYLESETITALIC, (WPARAM)st.nStyle, st.bItalic ? 1 : 0);
    }

    // 4) 行号栏
    SendEditor(SCI_STYLESETFORE, STYLE_LINENUMBER, th.crMarginFore);
    SendEditor(SCI_STYLESETBACK, STYLE_LINENUMBER, th.crMarginBack);

    // 5) 当前行 / 选区 / 光标 / 空白字符
    SendEditor(SCI_SETCARETLINEVISIBLE, m_bCaretLine ? 1 : 0);
    SendEditor(SCI_SETCARETLINEBACK, th.crCaretLine);
    SendEditor(SCI_SETSELBACK, TRUE, th.crSelectionBack);
    SendEditor(SCI_SETSELFORE, FALSE, 0);
    SendEditor(SCI_SETCARETFORE, th.crCaret);
    SendEditor(SCI_SETWHITESPACEFORE, TRUE, th.crMarginFore);
    SendEditor(SCI_SETWHITESPACEBACK, FALSE, th.crBack);

    // 6) 编辑器通用设置（幂等）
    SendEditor(SCI_SETTABWIDTH, EDITOR_TAB_WIDTH, 0);
    SendEditor(SCI_SETUSETABS, 1, 0);
    SendEditor(SCI_SETTABINDENTS, 1, 0);
    SendEditor(SCI_SETBACKSPACEUNINDENTS, 1, 0);

    // 行高对齐 HexEditor：其 HexView 行高 = 字体高 + 6px（18+6=24px）。
    // Scintilla 行高默认等于字体高，这里上下各加 2px 补足到约 24px。
    SendEditor(SCI_SETEXTRAASCENT, 2, 0);
    SendEditor(SCI_SETEXTRADESCENT, 2, 0);

    UpdateLineNumberMargin();
    ApplyFoldSettings();
}

// ===========================================================================
// 文本
// ===========================================================================
void CCodeEditorCtrl::SetTextUtf8(const std::string &utf8)
{
    if (!m_sci)
        return;
    SendEditor(SCI_SETTEXT, 0, (LPARAM)utf8.c_str());
    SendEditor(SCI_EMPTYUNDOBUFFER, 0, 0);
    SendEditor(SCI_SETSAVEPOINT, 0, 0);
    SendEditor(SCI_GOTOPOS, 0, 0);
    m_nLastLineCount = -1;
    UpdateLineNumberMargin();
}

std::string CCodeEditorCtrl::GetTextUtf8()
{
    if (!m_sci)
        return std::string();
    int nLen = (int)SendEditor(SCI_GETLENGTH, 0, 0);
    if (nLen <= 0)
        return std::string();
    std::string buf((size_t)nLen + 1, '\0');
    SendEditor(SCI_GETTEXT, (WPARAM)(nLen + 1), (LPARAM)&buf[0]);
    buf.resize((size_t)nLen);
    return buf;
}

std::string CCodeEditorCtrl::GetSelectionUtf8()
{
    if (!m_sci)
        return std::string();
    int nStart = (int)SendEditor(SCI_GETSELECTIONSTART, 0, 0);
    int nEnd = (int)SendEditor(SCI_GETSELECTIONEND, 0, 0);
    if (nEnd <= nStart)
        return std::string();
    return GetRangeText(nStart, nEnd);
}

std::string CCodeEditorCtrl::GetRangeText(int nFrom, int nTo)
{
    if (!m_sci || nTo <= nFrom)
        return std::string();
    std::string buf((size_t)(nTo - nFrom) + 1, '\0');
    Sci_TextRange tr;
    tr.chrg.cpMin = nFrom;
    tr.chrg.cpMax = nTo;
    tr.lpstrText = &buf[0];
    SendEditor(SCI_GETTEXTRANGE, 0, (LPARAM)&tr);
    buf.resize(strlen(buf.c_str()));
    return buf;
}

// ===========================================================================
// 视图选项
// ===========================================================================
void CCodeEditorCtrl::UpdateLineNumberMargin()
{
    if (!m_sci)
        return;

    if (!m_bLineNumber)
    {
        SendEditor(SCI_SETMARGINWIDTHN, 1, 0);
        return;
    }

    int nLines = (int)SendEditor(SCI_GETLINECOUNT, 0, 0);
    if (nLines < 1)
        nLines = 1;

    // 用最长行号文本量出宽度（多留一位，滚动时不会跳动）
    char szText[32] = {0};
    sprintf(szText, "_%d", nLines);
    int nWidth = (int)SendEditor(SCI_TEXTWIDTH, STYLE_LINENUMBER, (LPARAM)szText);
    SendEditor(SCI_SETMARGINTYPEN, 1, SC_MARGIN_NUMBER);
    SendEditor(SCI_SETMARGINWIDTHN, 1, nWidth);
}

// ===========================================================================
// 代码折叠
// ===========================================================================
void CCodeEditorCtrl::ApplyFoldSettings()
{
    if (!m_sci)
        return;

    const STheme &th = Theme::Get(m_nTheme);

    // 折叠标记用 Scintilla 的 +/- 空心小方块，配竖线和拐角连接折叠块。
    // 取色规则（见 LineMarker.cxx 的 DrawBox）：方块是 fore 填充 + back 描边，+/- 符号也画成 back；
    // 而 VLINE/拐角这类连线用的是 back。所以方块和连线要分别配色。
    struct SFoldMark
    {
        int nMarkNum;
        int nMarkType;
        bool bBox; // true = +/- 方块；false = 连线/拐角
    };
    static const SFoldMark s_marks[] = {
        {SC_MARKNUM_FOLDEROPEN, SC_MARK_BOXMINUS, true},            // 展开：方块里是减号
        {SC_MARKNUM_FOLDER, SC_MARK_BOXPLUS, true},                 // 收起：方块里是加号
        {SC_MARKNUM_FOLDERSUB, SC_MARK_VLINE, false},               // 折叠块内部的竖线
        {SC_MARKNUM_FOLDERTAIL, SC_MARK_LCORNER, false},            // 折叠块结尾的拐角
        {SC_MARKNUM_FOLDEREND, SC_MARK_BOXPLUSCONNECTED, true},     // 嵌套收起的最后一个
        {SC_MARKNUM_FOLDEROPENMID, SC_MARK_BOXMINUSCONNECTED, true}, // 嵌套展开的中间一个
        {SC_MARKNUM_FOLDERMIDTAIL, SC_MARK_TCORNER, false},         // 嵌套折叠块的中间拐角
    };

    // 方块填充色 / 符号色 / 连线色
    // Scintilla 的标记颜色没有 alpha 通道，做不到真正的透明；
    // 让方块填充色等于折叠栏底色，视觉上就是「空心方块」。
    COLORREF crBoxFill = th.crMarginBack;
    COLORREF crBoxSign = th.bDark ? RGB(0xA8, 0xA8, 0xA8) : RGB(0x60, 0x60, 0x60);
    COLORREF crLine = crBoxSign;

    for (int i = 0; i < (int)(sizeof(s_marks) / sizeof(s_marks[0])); i++)
    {
        const SFoldMark &m = s_marks[i];
        SendEditor(SCI_MARKERDEFINE, (WPARAM)m.nMarkNum, (LPARAM)m.nMarkType);
        if (m.bBox)
        {
            SendEditor(SCI_MARKERSETFORE, (WPARAM)m.nMarkNum, crBoxFill); // 方块填充
            SendEditor(SCI_MARKERSETBACK, (WPARAM)m.nMarkNum, crBoxSign); // 描边 + 符号
            SendEditor(SCI_MARKERSETBACKSELECTED, (WPARAM)m.nMarkNum, crBoxSign);
        }
        else
        {
            SendEditor(SCI_MARKERSETFORE, (WPARAM)m.nMarkNum, crLine);
            SendEditor(SCI_MARKERSETBACK, (WPARAM)m.nMarkNum, crLine); // 连线用 back
            SendEditor(SCI_MARKERSETBACKSELECTED, (WPARAM)m.nMarkNum, crLine);
        }
    }

    // 折叠栏底色并入行号栏，避免出现一条突兀的白边
    SendEditor(SCI_SETFOLDMARGINCOLOUR, TRUE, th.crMarginBack);
    SendEditor(SCI_SETFOLDMARGINHICOLOUR, TRUE, th.crMarginBack);

    SendEditor(SCI_SETMARGINTYPEN, FOLD_MARGIN, SC_MARGIN_SYMBOL);
    SendEditor(SCI_SETMARGINMASKN, FOLD_MARGIN, SC_MASK_FOLDERS);
    SendEditor(SCI_SETMARGINSENSITIVEN, FOLD_MARGIN, TRUE);

    // 自动折叠：只在存在折叠点时显示标记（SHOW），行内容变化时自动修正折叠状态（CHANGE）。
    // 不启用 CLICK —— 点击交给 OnScintillaNotify 里的 SCN_MARGINCLICK 处理，
    // 否则会和手写处理叠加导致一次点击来回切换两次。
    SendEditor(SCI_SETAUTOMATICFOLD, SC_AUTOMATICFOLD_SHOW | SC_AUTOMATICFOLD_CHANGE, 0);

    UpdateFoldMarginWidth();
}

void CCodeEditorCtrl::UpdateFoldMarginWidth()
{
    if (!m_sci)
        return;

    if (!m_bFolding)
    {
        SendEditor(SCI_SETMARGINWIDTHN, FOLD_MARGIN, 0);
        return;
    }

    // 按行高推算宽度，随字号/DPI 一起缩放
    int nLineHeight = (int)SendEditor(SCI_TEXTHEIGHT, 0, 0);
    if (nLineHeight <= 0)
        nLineHeight = 16;
    int nWidth = (int)(nLineHeight * 0.85f);
    if (nWidth < 12)
        nWidth = 12;
    SendEditor(SCI_SETMARGINWIDTHN, FOLD_MARGIN, nWidth);
}

void CCodeEditorCtrl::SetFoldingEnabled(bool bEnable)
{
    m_bFolding = bEnable;
    UpdateFoldMarginWidth();
}

void CCodeEditorCtrl::FoldAll()
{
    if (!m_sci)
        return;
    SendEditor(SCI_FOLDALL, SC_FOLDACTION_CONTRACT, 0);
}

void CCodeEditorCtrl::UnfoldAll()
{
    if (!m_sci)
        return;
    SendEditor(SCI_FOLDALL, SC_FOLDACTION_EXPAND, 0);
}

void CCodeEditorCtrl::ToggleFoldAtCaret()
{
    if (!m_sci)
        return;
    int nPos = (int)SendEditor(SCI_GETCURRENTPOS, 0, 0);
    int nLine = (int)SendEditor(SCI_LINEFROMPOSITION, (WPARAM)nPos, 0);
    int nLevel = (int)SendEditor(SCI_GETFOLDLEVEL, (WPARAM)nLine, 0);
    if (nLevel & SC_FOLDLEVELHEADERFLAG)
        SendEditor(SCI_TOGGLEFOLD, (WPARAM)nLine, 0);
}

void CCodeEditorCtrl::SetShowLineNumber(bool bShow)
{
    m_bLineNumber = bShow;
    UpdateLineNumberMargin();
}

void CCodeEditorCtrl::SetWordWrap(bool bWrap)
{
    m_bWordWrap = bWrap;
    if (!m_sci)
        return;
    SendEditor(SCI_SETWRAPMODE, bWrap ? SC_WRAP_WORD : SC_WRAP_NONE, 0);
    SendEditor(SCI_SETWRAPINDENTMODE, SC_WRAPINDENT_INDENT, 0);
}

void CCodeEditorCtrl::SetShowWhitespace(bool bShow)
{
    m_bShowWhitespace = bShow;
    if (!m_sci)
        return;
    SendEditor(SCI_SETVIEWWS, bShow ? SCWS_VISIBLEALWAYS : SCWS_INVISIBLE, 0);
    SendEditor(SCI_SETVIEWEOL, bShow ? 1 : 0, 0);
}

void CCodeEditorCtrl::SetShowIndentGuides(bool bShow)
{
    m_bShowIndentGuides = bShow;
    if (!m_sci)
        return;
    SendEditor(SCI_SETINDENTATIONGUIDES, bShow ? SC_IV_LOOKBOTH : SC_IV_NONE, 0);
}

void CCodeEditorCtrl::SetHighlightCaretLine(bool bShow)
{
    m_bCaretLine = bShow;
    if (!m_sci)
        return;
    SendEditor(SCI_SETCARETLINEVISIBLE, bShow ? 1 : 0, 0);
    SendEditor(SCI_SETCARETLINEBACK, Theme::Get(m_nTheme).crCaretLine, 0);
}

void CCodeEditorCtrl::ZoomIn()
{
    SendEditor(SCI_ZOOMIN, 0, 0);
    UpdateLineNumberMargin();
    UpdateFoldMarginWidth();
}

void CCodeEditorCtrl::ZoomOut()
{
    SendEditor(SCI_ZOOMOUT, 0, 0);
    UpdateLineNumberMargin();
    UpdateFoldMarginWidth();
}

void CCodeEditorCtrl::ZoomReset()
{
    SendEditor(SCI_SETZOOM, 0, 0);
    UpdateLineNumberMargin();
    UpdateFoldMarginWidth();
}

int CCodeEditorCtrl::GetZoom()
{
    return (int)SendEditor(SCI_GETZOOM, 0, 0);
}

// ===========================================================================
// 状态查询
// ===========================================================================
bool CCodeEditorCtrl::IsModified()
{
    return m_sci && SendEditor(SCI_GETMODIFY, 0, 0) != 0;
}

void CCodeEditorCtrl::MarkSavePoint()
{
    if (m_sci)
        SendEditor(SCI_SETSAVEPOINT, 0, 0);
}

int CCodeEditorCtrl::GetLineCount()
{
    return m_sci ? (int)SendEditor(SCI_GETLINECOUNT, 0, 0) : 1;
}

int CCodeEditorCtrl::GetCurrentLine()
{
    if (!m_sci)
        return 1;
    int nPos = (int)SendEditor(SCI_GETCURRENTPOS, 0, 0);
    return (int)SendEditor(SCI_LINEFROMPOSITION, (WPARAM)nPos, 0) + 1;
}

int CCodeEditorCtrl::GetCurrentColumn()
{
    if (!m_sci)
        return 1;
    int nPos = (int)SendEditor(SCI_GETCURRENTPOS, 0, 0);
    return (int)SendEditor(SCI_GETCOLUMN, (WPARAM)nPos, 0) + 1;
}

int CCodeEditorCtrl::GetSelectionLength()
{
    if (!m_sci)
        return 0;
    int nStart = (int)SendEditor(SCI_GETSELECTIONSTART, 0, 0);
    int nEnd = (int)SendEditor(SCI_GETSELECTIONEND, 0, 0);
    return nEnd - nStart;
}

int CCodeEditorCtrl::GetTextLength()
{
    return m_sci ? (int)SendEditor(SCI_GETLENGTH, 0, 0) : 0;
}

bool CCodeEditorCtrl::IsOvertype()
{
    return m_sci && SendEditor(SCI_GETOVERTYPE, 0, 0) != 0;
}

void CCodeEditorCtrl::SetOvertype(bool bOvertype)
{
    if (m_sci)
        SendEditor(SCI_SETOVERTYPE, bOvertype ? 1 : 0, 0);
}

void CCodeEditorCtrl::SetEolMode(ELineEnding eol)
{
    if (!m_sci)
        return;
    int nMode = SC_EOL_CRLF;
    if (eol == EOL_LF)
        nMode = SC_EOL_LF;
    else if (eol == EOL_CR)
        nMode = SC_EOL_CR;
    SendEditor(SCI_SETEOLMODE, nMode, 0);
}

// ===========================================================================
// 查找替换
// ===========================================================================
void CCodeEditorCtrl::ApplySearchFlags(const SSearchOptions &opt)
{
    int nFlags = 0;
    if (opt.bMatchCase)
        nFlags |= SCFIND_MATCHCASE;
    if (opt.bWholeWord)
        nFlags |= SCFIND_WHOLEWORD;
    if (opt.bRegex)
        nFlags |= SCFIND_REGEXP | SCFIND_POSIX;
    SendEditor(SCI_SETSEARCHFLAGS, nFlags, 0);
}

int CCodeEditorCtrl::SearchInRange(int nStart, int nEnd, const std::string &strFind)
{
    SendEditor(SCI_SETTARGETSTART, nStart, 0);
    SendEditor(SCI_SETTARGETEND, nEnd, 0);
    return (int)SendEditor(SCI_SEARCHINTARGET, (WPARAM)strFind.size(), (LPARAM)strFind.c_str());
}

bool CCodeEditorCtrl::FindNext(const std::wstring &strFind, const SSearchOptions &opt)
{
    if (!m_sci || strFind.empty())
        return false;

    std::string u8Find = Enc::WideToUtf8(strFind);
    if (u8Find.empty())
        return false;

    ApplySearchFlags(opt);

    int nLen = (int)SendEditor(SCI_GETLENGTH, 0, 0);
    int nSelStart = (int)SendEditor(SCI_GETSELECTIONSTART, 0, 0);
    int nSelEnd = (int)SendEditor(SCI_GETSELECTIONEND, 0, 0);

    int nFound = -1;
    if (opt.bForward)
    {
        nFound = SearchInRange(nSelEnd, nLen, u8Find);
        if (nFound < 0 && opt.bWrap)
            nFound = SearchInRange(0, nLen, u8Find);
    }
    else
    {
        int nFrom = nSelStart > 0 ? nSelStart - 1 : 0;
        nFound = SearchInRange(nFrom, 0, u8Find);
        if (nFound < 0 && opt.bWrap)
            nFound = SearchInRange(nLen, 0, u8Find);
    }

    if (nFound < 0)
        return false;

    int nTStart = (int)SendEditor(SCI_GETTARGETSTART, 0, 0);
    int nTEnd = (int)SendEditor(SCI_GETTARGETEND, 0, 0);

    if (opt.bForward)
        SendEditor(SCI_SETSEL, (WPARAM)nTStart, (LPARAM)nTEnd);
    else
        SendEditor(SCI_SETSEL, (WPARAM)nTEnd, (LPARAM)nTStart);

    SendEditor(SCI_SCROLLCARET, 0, 0);
    return true;
}

bool CCodeEditorCtrl::ReplaceCurrent(const std::wstring &strFind, const std::wstring &strReplace,
                                     const SSearchOptions &opt)
{
    if (!m_sci || strFind.empty())
        return false;

    std::string u8Repl = Enc::WideToUtf8(strReplace);
    ApplySearchFlags(opt);

    int nTStart = (int)SendEditor(SCI_GETTARGETSTART, 0, 0);
    int nTEnd = (int)SendEditor(SCI_GETTARGETEND, 0, 0);
    int nSelStart = (int)SendEditor(SCI_GETSELECTIONSTART, 0, 0);
    int nSelEnd = (int)SendEditor(SCI_GETSELECTIONEND, 0, 0);

    // 只有当前选区正好是上一次搜索命中的区间时才替换，否则先定位
    if (nSelStart == nTStart && nSelEnd == nTEnd && nTEnd > nTStart)
    {
        SendEditor(SCI_SETTARGETSTART, nTStart, 0);
        SendEditor(SCI_SETTARGETEND, nTEnd, 0);
        if (opt.bRegex)
            SendEditor(SCI_REPLACETARGETRE, (WPARAM)-1, (LPARAM)u8Repl.c_str());
        else
            SendEditor(SCI_REPLACETARGET, (WPARAM)-1, (LPARAM)u8Repl.c_str());
    }

    return FindNext(strFind, opt);
}

int CCodeEditorCtrl::ReplaceAll(const std::wstring &strFind, const std::wstring &strReplace,
                                const SSearchOptions &opt)
{
    if (!m_sci || strFind.empty())
        return 0;

    std::string u8Find = Enc::WideToUtf8(strFind);
    std::string u8Repl = Enc::WideToUtf8(strReplace);
    if (u8Find.empty())
        return 0;

    ApplySearchFlags(opt);

    int nCount = 0;
    int nPos = 0;

    SendEditor(SCI_BEGINUNDOACTION, 0, 0);
    for (;;)
    {
        int nLen = (int)SendEditor(SCI_GETLENGTH, 0, 0);
        if (nPos > nLen)
            break;

        int nFound = SearchInRange(nPos, nLen, u8Find);
        if (nFound < 0)
            break;

        int nTStart = (int)SendEditor(SCI_GETTARGETSTART, 0, 0);
        int nTEnd = (int)SendEditor(SCI_GETTARGETEND, 0, 0);
        SendEditor(SCI_SETTARGETSTART, nTStart, 0);
        SendEditor(SCI_SETTARGETEND, nTEnd, 0);

        int nNewLen = (int)(opt.bRegex
                                ? SendEditor(SCI_REPLACETARGETRE, (WPARAM)-1, (LPARAM)u8Repl.c_str())
                                : SendEditor(SCI_REPLACETARGET, (WPARAM)-1, (LPARAM)u8Repl.c_str()));
        nCount++;

        if (nTEnd == nTStart)
            nPos = nTStart + (nNewLen > 0 ? nNewLen : 1); // 空匹配保护，避免死循环
        else
            nPos = nTStart + nNewLen;
    }
    SendEditor(SCI_ENDUNDOACTION, 0, 0);

    return nCount;
}

int CCodeEditorCtrl::MarkAll(const std::wstring &strFind, const SSearchOptions &opt)
{
    if (!m_sci || strFind.empty())
        return 0;

    std::string u8Find = Enc::WideToUtf8(strFind);
    if (u8Find.empty())
        return 0;

    // 指示器 0：圆角框，标出所有命中
    SendEditor(SCI_INDICSETSTYLE, 0, INDIC_ROUNDBOX);
    SendEditor(SCI_INDICSETALPHA, 0, 90);
    SendEditor(SCI_INDICSETUNDER, 0, 1);
    SendEditor(SCI_INDICSETFORE, 0, Theme::Get(m_nTheme).crRole[ROLE_NUMBER]);
    SendEditor(SCI_SETINDICATORCURRENT, 0, 0);

    ClearMarks();
    ApplySearchFlags(opt);

    int nCount = 0;
    int nPos = 0;
    for (;;)
    {
        int nLen = (int)SendEditor(SCI_GETLENGTH, 0, 0);
        if (nPos > nLen)
            break;
        int nFound = SearchInRange(nPos, nLen, u8Find);
        if (nFound < 0)
            break;
        int nTStart = (int)SendEditor(SCI_GETTARGETSTART, 0, 0);
        int nTEnd = (int)SendEditor(SCI_GETTARGETEND, 0, 0);
        if (nTEnd > nTStart)
        {
            SendEditor(SCI_INDICATORFILLRANGE, (WPARAM)nTStart, (LPARAM)(nTEnd - nTStart));
            nCount++;
            nPos = nTEnd;
        }
        else
        {
            nPos = nTStart + 1;
        }
    }
    return nCount;
}

void CCodeEditorCtrl::ClearMarks()
{
    if (!m_sci)
        return;
    SendEditor(SCI_SETINDICATORCURRENT, 0, 0);
    int nLen = (int)SendEditor(SCI_GETLENGTH, 0, 0);
    SendEditor(SCI_INDICATORCLEARRANGE, 0, (LPARAM)nLen);
}

void CCodeEditorCtrl::GotoLine(int nLine)
{
    if (!m_sci)
        return;
    int nLines = GetLineCount();
    if (nLine < 1)
        nLine = 1;
    if (nLine > nLines)
        nLine = nLines;
    int nPos = (int)SendEditor(SCI_POSITIONFROMLINE, (WPARAM)(nLine - 1), 0);
    SendEditor(SCI_GOTOPOS, (WPARAM)nPos, 0);
    SendEditor(SCI_SCROLLCARET, 0, 0);
}

// ===========================================================================
// 行 / 块编辑
// ===========================================================================
void CCodeEditorCtrl::DuplicateLine()
{
    SendEditor(SCI_LINEDUPLICATE, 0, 0);
}

void CCodeEditorCtrl::DeleteCurrentLine()
{
    SendEditor(SCI_LINEDELETE, 0, 0);
}

void CCodeEditorCtrl::MoveLineUp()
{
    SendEditor(SCI_MOVESELECTEDLINESUP, 0, 0);
}

void CCodeEditorCtrl::MoveLineDown()
{
    SendEditor(SCI_MOVESELECTEDLINESDOWN, 0, 0);
}

void CCodeEditorCtrl::ToggleLineComment()
{
    const SLangDef *pDef = Lang::Get(m_nLang);
    if (!m_sci || !pDef->pszLineComment)
        return;

    std::string strCmt(pDef->pszLineComment);
    int nSelStart = (int)SendEditor(SCI_GETSELECTIONSTART, 0, 0);
    int nSelEnd = (int)SendEditor(SCI_GETSELECTIONEND, 0, 0);
    int nLineFrom = (int)SendEditor(SCI_LINEFROMPOSITION, (WPARAM)nSelStart, 0);
    int nLineTo =
        (int)SendEditor(SCI_LINEFROMPOSITION, (WPARAM)(nSelEnd > nSelStart ? nSelEnd - 1 : nSelEnd),
                        0);

    // 先判断是否所有非空行都已注释
    bool bAllCommented = true;
    int nNonEmpty = 0;
    for (int l = nLineFrom; l <= nLineTo; l++)
    {
        int nIndentPos = (int)SendEditor(SCI_GETLINEINDENTPOSITION, (WPARAM)l, 0);
        int nLineEndPos = (int)SendEditor(SCI_GETLINEENDPOSITION, (WPARAM)l, 0);
        if (nIndentPos >= nLineEndPos)
            continue; // 空行
        nNonEmpty++;
        std::string strHead = GetRangeText(nIndentPos, nIndentPos + (int)strCmt.size());
        if (strHead != strCmt)
        {
            bAllCommented = false;
            break;
        }
    }
    if (nNonEmpty == 0)
        return;

    SendEditor(SCI_BEGINUNDOACTION, 0, 0);
    if (bAllCommented)
    {
        // 自下而上删除，避免位置偏移
        for (int l = nLineTo; l >= nLineFrom; l--)
        {
            int nIndentPos = (int)SendEditor(SCI_GETLINEINDENTPOSITION, (WPARAM)l, 0);
            int nLineEndPos = (int)SendEditor(SCI_GETLINEENDPOSITION, (WPARAM)l, 0);
            if (nIndentPos >= nLineEndPos)
                continue;
            int nDel = (int)strCmt.size();
            // 顺带删掉注释符后面的一个空格
            std::string strAfter =
                GetRangeText(nIndentPos + nDel, nIndentPos + nDel + 1);
            if (strAfter == " ")
                nDel++;
            SendEditor(SCI_DELETERANGE, (WPARAM)nIndentPos, (LPARAM)nDel);
        }
    }
    else
    {
        for (int l = nLineTo; l >= nLineFrom; l--)
        {
            int nIndentPos = (int)SendEditor(SCI_GETLINEINDENTPOSITION, (WPARAM)l, 0);
            int nLineEndPos = (int)SendEditor(SCI_GETLINEENDPOSITION, (WPARAM)l, 0);
            if (nIndentPos >= nLineEndPos)
                continue;
            std::string strIns = strCmt + " ";
            SendEditor(SCI_INSERTTEXT, (WPARAM)nIndentPos, (LPARAM)strIns.c_str());
        }
    }
    SendEditor(SCI_ENDUNDOACTION, 0, 0);
}

void CCodeEditorCtrl::ToggleBlockComment()
{
    const SLangDef *pDef = Lang::Get(m_nLang);
    if (!m_sci || !pDef->pszBlockStart || !pDef->pszBlockEnd)
        return;

    int nSelStart = (int)SendEditor(SCI_GETSELECTIONSTART, 0, 0);
    int nSelEnd = (int)SendEditor(SCI_GETSELECTIONEND, 0, 0);
    if (nSelEnd <= nSelStart)
        return;

    std::string strBegin(pDef->pszBlockStart);
    std::string strEnd(pDef->pszBlockEnd);
    std::string strSel = GetRangeText(nSelStart, nSelEnd);
    if (strSel.empty())
        return;

    SendEditor(SCI_BEGINUNDOACTION, 0, 0);
    if (strSel.size() >= strBegin.size() + strEnd.size() &&
        strSel.compare(0, strBegin.size(), strBegin) == 0 &&
        strSel.compare(strSel.size() - strEnd.size(), strEnd.size(), strEnd) == 0)
    {
        std::string strInner = strSel.substr(strBegin.size(),
                                             strSel.size() - strBegin.size() - strEnd.size());
        SendEditor(SCI_SETTARGETSTART, nSelStart, 0);
        SendEditor(SCI_SETTARGETEND, nSelEnd, 0);
        SendEditor(SCI_REPLACETARGET, (WPARAM)-1, (LPARAM)strInner.c_str());
        SendEditor(SCI_SETSEL, (WPARAM)nSelStart, (LPARAM)(nSelStart + (int)strInner.size()));
    }
    else
    {
        std::string strNew = strBegin + " " + strSel + " " + strEnd;
        SendEditor(SCI_SETTARGETSTART, nSelStart, 0);
        SendEditor(SCI_SETTARGETEND, nSelEnd, 0);
        SendEditor(SCI_REPLACETARGET, (WPARAM)-1, (LPARAM)strNew.c_str());
        SendEditor(SCI_SETSEL, (WPARAM)nSelStart, (LPARAM)(nSelStart + (int)strNew.size()));
    }
    SendEditor(SCI_ENDUNDOACTION, 0, 0);
}

void CCodeEditorCtrl::TransformSelection(bool bUpper)
{
    SendEditor(bUpper ? SCI_UPPERCASE : SCI_LOWERCASE, 0, 0);
}

void CCodeEditorCtrl::IndentSelection(bool bIndent)
{
    SendEditor(bIndent ? SCI_TAB : SCI_BACKTAB, 0, 0);
}

void CCodeEditorCtrl::SelectAllText()
{
    SendEditor(SCI_SELECTALL, 0, 0);
}

void CCodeEditorCtrl::TrimTrailingWhitespace()
{
    if (!m_sci)
        return;
    std::string strText = GetTextUtf8();
    if (strText.empty())
        return;

    std::string strOut;
    strOut.reserve(strText.size());
    size_t i = 0;
    while (i < strText.size())
    {
        size_t nLineEnd = strText.find('\n', i);
        if (nLineEnd == std::string::npos)
            nLineEnd = strText.size();
        size_t e = nLineEnd;
        while (e > i && (strText[e - 1] == ' ' || strText[e - 1] == '\t'))
            e--;
        strOut.append(strText, i, e - i);
        if (nLineEnd < strText.size())
            strOut.push_back('\n');
        i = nLineEnd + 1;
    }

    if (strOut == strText)
        return;

    int nPos = (int)SendEditor(SCI_GETCURRENTPOS, 0, 0);
    int nFirstVisible = (int)SendEditor(SCI_GETFIRSTVISIBLELINE, 0, 0);
    SendEditor(SCI_BEGINUNDOACTION, 0, 0);
    SendEditor(SCI_SETTEXT, 0, (LPARAM)strOut.c_str());
    SendEditor(SCI_ENDUNDOACTION, 0, 0);

    int nLen = (int)SendEditor(SCI_GETLENGTH, 0, 0);
    if (nPos > nLen)
        nPos = nLen;
    SendEditor(SCI_GOTOPOS, (WPARAM)nPos, 0);
    SendEditor(SCI_SETFIRSTVISIBLELINE, (WPARAM)nFirstVisible, 0);
}

// ===========================================================================
// 通知处理
// ===========================================================================
void CCodeEditorCtrl::OnScintillaNotify(const SCNotification &scn)
{
    __baseCls::OnScintillaNotify(scn); // 保留基类的自动完成逻辑

    if (!m_sci)
        return;

    switch (scn.nmhdr.code)
    {
    case SCN_CHARADDED:
        if (scn.ch == '\n' && !m_bInAutoIndent)
            DoAutoIndent();
        break;

    case SCN_UPDATEUI:
    {
        int nLines = (int)SendEditor(SCI_GETLINECOUNT, 0, 0);
        if (nLines != m_nLastLineCount)
        {
            m_nLastLineCount = nLines;
            UpdateLineNumberMargin();
        }
        if (m_pHost)
            m_pHost->OnEditorUpdateUI(this);
        break;
    }

    case SCN_MARGINCLICK:
        // 点折叠栏：切换该行折叠状态。行号栏（margin 1）的点击不处理。
        if (scn.margin == FOLD_MARGIN)
        {
            int nLine = (int)SendEditor(SCI_LINEFROMPOSITION, (WPARAM)scn.position, 0);
            int nLevel = (int)SendEditor(SCI_GETFOLDLEVEL, (WPARAM)nLine, 0);
            if (nLevel & SC_FOLDLEVELHEADERFLAG)
                SendEditor(SCI_TOGGLEFOLD, (WPARAM)nLine, 0);
        }
        break;

    case SCN_SAVEPOINTREACHED:
    case SCN_SAVEPOINTLEFT:
    {
        bool bModified = IsModified();
        if (bModified != m_bLastModified)
        {
            m_bLastModified = bModified;
            if (m_pHost)
                m_pHost->OnEditorModified(this);
        }
        break;
    }
    default:
        break;
    }
}

// 回车后自动继承上一行缩进（Notepad++ 同类行为）
void CCodeEditorCtrl::DoAutoIndent()
{
    const SLangDef *pDef = Lang::Get(m_nLang);
    if (!pDef->bAutoIndent)
        return;

    int nPos = (int)SendEditor(SCI_GETCURRENTPOS, 0, 0);
    int nLine = (int)SendEditor(SCI_LINEFROMPOSITION, (WPARAM)nPos, 0);
    if (nLine <= 0)
        return;

    int nPrevStart = (int)SendEditor(SCI_POSITIONFROMLINE, (WPARAM)(nLine - 1), 0);
    int nPrevIndent = (int)SendEditor(SCI_GETLINEINDENTPOSITION, (WPARAM)(nLine - 1), 0);
    int nIndentLen = nPrevIndent - nPrevStart;
    if (nIndentLen <= 0)
        return;
    if (nIndentLen > 256)
        nIndentLen = 256;

    std::string strIndent = GetRangeText(nPrevStart, nPrevStart + nIndentLen);
    if (strIndent.empty())
        return;
    // 只接受空白缩进
    for (size_t i = 0; i < strIndent.size(); i++)
    {
        if (strIndent[i] != ' ' && strIndent[i] != '\t')
            return;
    }

    m_bInAutoIndent = true;
    SendEditor(SCI_BEGINUNDOACTION, 0, 0);
    SendEditor(SCI_INSERTTEXT, (WPARAM)nPos, (LPARAM)strIndent.c_str());
    SendEditor(SCI_GOTOPOS, (WPARAM)(nPos + (int)strIndent.size()), 0);
    SendEditor(SCI_ENDUNDOACTION, 0, 0);
    m_bInAutoIndent = false;
}

// ===========================================================================
// 快捷键
// ===========================================================================
bool CCodeEditorCtrl::HandleShortcut(UINT nChar)
{
    if (!(::GetKeyState(VK_CONTROL) & 0x8000))
        return false;

    const bool bShift = (::GetKeyState(VK_SHIFT) & 0x8000) != 0;
    const bool bAlt = (::GetKeyState(VK_MENU) & 0x8000) != 0;
    if (bAlt)
        return false;

    int nCmd = 0;
    switch (nChar)
    {
    case 'N':
        nCmd = CMD_FILE_NEW;
        break;
    case 'O':
        nCmd = CMD_FILE_OPEN;
        break;
    case 'S':
        nCmd = bShift ? CMD_FILE_SAVEAS : CMD_FILE_SAVE;
        break;
    case 'W':
        nCmd = CMD_FILE_CLOSE;
        break;
    case 'F':
        nCmd = CMD_SEARCH_FIND;
        break;
    case 'H':
        nCmd = CMD_SEARCH_REPLACE;
        break;
    case 'G':
        nCmd = CMD_SEARCH_GOTO;
        break;
    case 'D':
        nCmd = CMD_EDIT_DUP_LINE;
        break;
    case 'L':
        nCmd = CMD_EDIT_DEL_LINE;
        break;
    case 'Q':
        nCmd = CMD_EDIT_COMMENT;
        break;
    case VK_TAB:
        nCmd = bShift ? CMD_TAB_PREV : CMD_TAB_NEXT;
        break;
    case VK_F3:
        nCmd = bShift ? CMD_SEARCH_PREV : CMD_SEARCH_NEXT;
        break;
    case VK_OEM_3: // Ctrl+` 缩放重置
        nCmd = CMD_VIEW_ZOOMRESET;
        break;
    default:
        return false;
    }

    if (nCmd && m_pHost)
    {
        m_pHost->OnEditorShortcut(this, nCmd);
        return true;
    }
    return false;
}

void CCodeEditorCtrl::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
    if (HandleShortcut(nChar))
    {
        SetMsgHandled(TRUE);
        return;
    }
    // 未处理的按键继续交给 SScintillaView 转发给 Scintilla 引擎
    SetMsgHandled(FALSE);
}

// ===========================================================================
// 浮层滚动条（Win11 风格）
//   sbWid=0 → SPanel 不再为滚动条预留布局空间、也不自绘；
//   这里在 SScintillaView 绘制完之后叠加自绘：静止 6px 细条、悬停 14px 显箭头，
//   横竖通用，全程不改变布局、内容不重排。
//   注意：FillSolidRect/FillSolidRoundRect 走 SColor(cr)，高位字节是 alpha，
//   所以颜色必须带 0xFF（Theme 里的颜色是普通 RGB，混色时统一补上）。
// ===========================================================================
static const int kSbRestW = 6;
static const int kSbHoverW = 14;
static const int kSbMinThumb = 24;

// 自动化验证用开关：本机前台常被别的进程占住，真实光标进不到本窗口，
// 系统会立刻补发 WM_MOUSELEAVE 把悬停态清掉。设 ED_FORCE_HOVER=1 可锁定悬停态。
static bool EdForceHover()
{
    static int s = -1;
    if (s < 0)
    {
        char b[8] = {0};
        s = (GetEnvironmentVariableA("ED_FORCE_HOVER", b, sizeof(b)) > 0 && b[0] == '1') ? 1 : 0;
    }
    return s == 1;
}

static COLORREF SbBlend(COLORREF fg, COLORREF bg, int a)
{
    int r = (GetRValue(fg) * a + GetRValue(bg) * (255 - a)) / 255;
    int g = (GetGValue(fg) * a + GetGValue(bg) * (255 - a)) / 255;
    int b = (GetBValue(fg) * a + GetBValue(bg) * (255 - a)) / 255;
    return 0xFF000000u | RGB(r, g, b);
}

// 画一个三角形箭头。
//   bVert=true 画上/下三角，false 画左/右三角；
//   bToStart=true 表示尖端朝「起点侧」（竖直=上、水平=左）。
static void SbDrawArrow(IRenderTarget *pRT, const CRect &rcCell, bool bVert, bool bToStart,
                        COLORREF cr)
{
    int h = bVert ? rcCell.Height() : rcCell.Width();
    int rows = (h - 4) / 2;
    if (rows < 2)
        rows = 2;
    if (bVert)
    {
        int cx = rcCell.CenterPoint().x;
        int top = rcCell.top + (h - rows) / 2;
        for (int i = 0; i < rows; i++)
        {
            int w = 1 + 2 * i;
            int y = bToStart ? (top + i) : (top + rows - 1 - i);
            CRect r(cx - w / 2, y, cx - w / 2 + w, y + 1);
            pRT->FillSolidRect(&r, cr);
        }
    }
    else
    {
        int cy = rcCell.CenterPoint().y;
        int left = rcCell.left + (h - rows) / 2;
        for (int i = 0; i < rows; i++)
        {
            int w = 1 + 2 * i;
            int x = bToStart ? (left + i) : (left + rows - 1 - i);
            CRect r(x, cy - w / 2, x + 1, cy - w / 2 + w);
            pRT->FillSolidRect(&r, cr);
        }
    }
}

bool CCodeEditorCtrl::SbNeedV()
{
    return HasScrollBar(TRUE) != FALSE;
}

bool CCodeEditorCtrl::SbNeedH()
{
    return HasScrollBar(FALSE) != FALSE;
}

bool CCodeEditorCtrl::SbHoverActive() const
{
    return m_bSbHoverV || m_bSbHoverH || EdForceHover();
}

int CCodeEditorCtrl::SbThick(bool bVert) const
{
    bool hv = (bVert ? m_bSbHoverV : m_bSbHoverH) || EdForceHover();
    return hv ? kSbHoverW : kSbRestW;
}

CRect CCodeEditorCtrl::SbTrack(bool bVert) const
{
    CRect rc;
    GetClientRect(&rc);
    int w = SbThick(bVert);
    if (bVert)
        return CRect(rc.Width() - w, 0, rc.Width(), rc.Height());
    return CRect(0, rc.Height() - w, rc.Width(), rc.Height());
}

// 滑块可移动区间：轨道两端是箭头按钮的位置，滑块只能在两者之间滑动。
// 注意这里**不管是否悬停都要内缩**：静止态虽然不画箭头，但也要把箭头的位置空出来，
// 否则悬停时箭头一出现，滑块就会被挤下去 14px（看起来像"跳了一下"）。
CRect CCodeEditorCtrl::SbThumbTrack(bool bVert) const
{
    CRect tr = SbTrack(bVert);
    CRect inner = tr;
    if (bVert)
    {
        inner.top += kSbHoverW;
        inner.bottom -= kSbHoverW;
        if (inner.Height() < kSbMinThumb)
            return tr; // 轨道太短，退化为整条
    }
    else
    {
        inner.left += kSbHoverW;
        inner.right -= kSbHoverW;
        if (inner.Width() < kSbMinThumb)
            return tr;
    }
    return inner;
}

CRect CCodeEditorCtrl::SbThumb(bool bVert)
{
    if (!(bVert ? SbNeedV() : SbNeedH()))
        return CRect(0, 0, 0, 0);
    const SCROLLINFO *psi = GetScrollBarInfo(bVert);
    if (!psi || psi->nPage <= 0)
        return CRect(0, 0, 0, 0);
    CRect tr = SbThumbTrack(bVert);
    int trackLen = bVert ? tr.Height() : tr.Width();
    if (trackLen <= 0)
        return CRect(0, 0, 0, 0);

    int nRange = psi->nMax + 1; // nMax 是最大位置，总范围要 +1
    if (nRange <= 0)
        return CRect(0, 0, 0, 0);
    int thumbLen = (int)((long long)trackLen * psi->nPage / nRange);
    if (thumbLen < kSbMinThumb)
        thumbLen = kSbMinThumb;
    if (thumbLen > trackLen)
        thumbLen = trackLen;

    int maxScroll = nRange - psi->nPage;
    int pos = psi->nPos;
    if (pos < 0)
        pos = 0;
    if (pos > maxScroll)
        pos = maxScroll;
    int off = 0;
    if (maxScroll > 0)
        off = (int)((long long)(trackLen - thumbLen) * pos / maxScroll);
    if (bVert)
        return CRect(tr.left, tr.top + off, tr.right, tr.top + off + thumbLen);
    return CRect(tr.left + off, tr.top, tr.left + off + thumbLen, tr.bottom);
}

void CCodeEditorCtrl::DrawOverlayScroll(IRenderTarget *pRT)
{
    if (!SbNeedV() && !SbNeedH())
        return;
    COLORREF crBg = Theme::Get(m_nTheme).crBack;
    int lum = (GetRValue(crBg) * 299 + GetGValue(crBg) * 587 + GetBValue(crBg) * 114) / 1000;
    bool bDark = lum < 128;
    COLORREF crThumb = bDark ? RGB(0xB4, 0xB4, 0xB4) : RGB(0x66, 0x66, 0x66);
    COLORREF crThumbC = SbBlend(crThumb, crBg, bDark ? 150 : 140);
    COLORREF crTrackC = SbBlend(crThumb, crBg, bDark ? 42 : 34);

    for (int pass = 0; pass < 2; pass++)
    {
        bool bVert = (pass == 0);
        if (!(bVert ? SbNeedV() : SbNeedH()))
            continue;
        CRect tr = SbTrack(bVert);
        CRect th = SbThumb(bVert);
        bool hv = ((bVert ? m_bSbHoverV : m_bSbHoverH) || EdForceHover());

        if (hv)
        {
            pRT->FillSolidRect(&tr, crTrackC);
            if (bVert)
            {
                // 顶端 = 上三角，底端 = 下三角
                CRect a1(tr.left, tr.top, tr.right, tr.top + kSbHoverW);
                CRect a2(tr.left, tr.bottom - kSbHoverW, tr.right, tr.bottom);
                SbDrawArrow(pRT, a1, true, true, crThumbC);
                SbDrawArrow(pRT, a2, true, false, crThumbC);
            }
            else
            {
                // 左端 = 左三角，右端 = 右三角
                CRect a1(tr.left, tr.top, tr.left + kSbHoverW, tr.bottom);
                CRect a2(tr.right - kSbHoverW, tr.top, tr.right, tr.bottom);
                SbDrawArrow(pRT, a1, false, true, crThumbC);
                SbDrawArrow(pRT, a2, false, false, crThumbC);
            }
        }
        if (th.Height() > 0 && th.Width() > 0)
        {
            // 圆角胶囊：FillSolidRoundRect 内部内缩 0.5px 且带抗锯齿，
            // 窄条上再留 inset 会细到看不清，所以静止态不内缩、悬停态才内缩 3px。
            int inset = hv ? 3 : 0;
            CRect ti = th;
            if (bVert)
            {
                ti.left += inset;
                ti.right -= inset;
                ti.top += 1;
                ti.bottom -= 1;
            }
            else
            {
                ti.top += inset;
                ti.bottom -= inset;
                ti.left += 1;
                ti.right -= 1;
            }
            if (ti.Width() > 0 && ti.Height() > 0)
            {
                int rad = (bVert ? ti.Width() : ti.Height()) / 2;
                pRT->FillSolidRoundRect(&ti, CPoint(rad, rad), crThumbC);
            }
        }
    }
}

void CCodeEditorCtrl::UpdateSbHover(CPoint ptLocal)
{
    CRect rc;
    GetClientRect(&rc);
    int hitW = kSbRestW + 6;
    bool hvV = SbNeedV() && ptLocal.x >= rc.Width() - hitW;
    bool hvH = SbNeedH() && ptLocal.y >= rc.Height() - hitW;
    if (EdForceHover())
    {
        hvV = SbNeedV();
        hvH = SbNeedH();
    }
    if (hvV != m_bSbHoverV || hvH != m_bSbHoverH)
    {
        m_bSbHoverV = hvV;
        m_bSbHoverH = hvH;
        Invalidate();
    }
}

bool CCodeEditorCtrl::SbHandleDown(CPoint ptLocal)
{
    CRect rc;
    GetClientRect(&rc);
    int hitW = kSbRestW + 6;

    for (int pass = 0; pass < 2; pass++)
    {
        bool bVert = (pass == 0);
        if (!(bVert ? SbNeedV() : SbNeedH()))
            continue;
        if (bVert ? (ptLocal.x < rc.Width() - hitW) : (ptLocal.y < rc.Height() - hitW))
            continue;

        CRect th = SbThumb(bVert);
        if ((bVert ? th.Height() : th.Width()) > 0 &&
            (bVert ? (ptLocal.y >= th.top && ptLocal.y < th.bottom)
                   : (ptLocal.x >= th.left && ptLocal.x < th.right)))
        {
            if (bVert)
            {
                m_bSbDragV = true;
                m_nSbGrabV = ptLocal.y - th.top;
            }
            else
            {
                m_bSbDragH = true;
                m_nSbGrabH = ptLocal.x - th.left;
            }
            return true;
        }
        // 点击滑块以外：整页翻动
        const SCROLLINFO *psi = GetScrollBarInfo(bVert);
        if (!psi)
            return true;
        int page = psi->nPage > 1 ? psi->nPage - 1 : 1;
        bool bBefore = bVert ? (ptLocal.y < th.top) : (ptLocal.x < th.left);
        int np = psi->nPos + (bBefore ? -page : page);
        if (np < 0)
            np = 0;
        if (np > psi->nMax)
            np = psi->nMax;
        ScrollToPos(bVert, np); // SB_THUMBTRACK：SScintillaView 会把位置推给引擎
        Invalidate();
        return true;
    }
    return false;
}

void CCodeEditorCtrl::SbUpdateDrag(CPoint ptLocal)
{
    bool bVert = m_bSbDragV;
    if (!bVert && !m_bSbDragH)
        return;
    const SCROLLINFO *psi = GetScrollBarInfo(bVert);
    if (!psi)
        return;
    // 与 SbThumb 用同一个「可移动区间」，否则悬停时箭头按钮占位会让拖动与显示不一致
    CRect tr = SbThumbTrack(bVert);
    CRect th = SbThumb(bVert);
    int trackLen = bVert ? tr.Height() : tr.Width();
    int thumbLen = bVert ? th.Height() : th.Width();
    if (trackLen <= thumbLen || thumbLen <= 0)
        return;
    int nRange = psi->nMax + 1;
    int maxScroll = nRange - psi->nPage;
    if (maxScroll <= 0)
        return;
    int off = bVert ? (ptLocal.y - m_nSbGrabV - tr.top) : (ptLocal.x - m_nSbGrabH - tr.left);
    int pos = (int)((long long)off * maxScroll / (trackLen - thumbLen));
    if (pos < 0)
        pos = 0;
    if (pos > maxScroll)
        pos = maxScroll;
    ScrollToPos(bVert, pos);
    Invalidate();
}

void CCodeEditorCtrl::OnPaintEx(IRenderTarget *pRT)
{
    // 基类用 GDI 直接画 Scintilla 内容，返回后视口原点已还原；
    // 浮层滚动条要用控件本地坐标，所以这里自行平移一次。
    SScintillaView::OnPaint(pRT);
    CRect rc;
    GetClientRect(&rc);
    pRT->OffsetViewportOrg(rc.left, rc.top);
    DrawOverlayScroll(pRT);
    pRT->OffsetViewportOrg(-rc.left, -rc.top);
}

void CCodeEditorCtrl::OnMouseMoveEx(UINT nFlags, CPoint pt)
{
    CPoint ptLocal = pt - GetClientRect().TopLeft();
    if (m_bSbDragV || m_bSbDragH)
    {
        // 在窗口外松开左键时收不到 WM_LBUTTONUP，这里按按键状态兜底结束拖动
        if (!(nFlags & MK_LBUTTON))
        {
            m_bSbDragV = false;
            m_bSbDragH = false;
            ReleaseCapture();
        }
        else
        {
            SbUpdateDrag(ptLocal);
            return;
        }
    }
    UpdateSbHover(ptLocal);
    SScintillaView::OnMouseMove(nFlags, pt);
}

void CCodeEditorCtrl::OnLButtonDownEx(UINT nFlags, CPoint pt)
{
    CPoint ptLocal = pt - GetClientRect().TopLeft();
    if (SbHandleDown(ptLocal))
    {
        SetCapture();
        return; // 滚动条交互不再交给引擎（否则会开始选文本）
    }
    SScintillaView::OnLButtonDown(nFlags, pt);
}

void CCodeEditorCtrl::OnLButtonUpEx(UINT nFlags, CPoint pt)
{
    if (m_bSbDragV || m_bSbDragH)
    {
        m_bSbDragV = false;
        m_bSbDragH = false;
        ReleaseCapture();
        return;
    }
    SScintillaView::OnLButtonUp(nFlags, pt);
}

void CCodeEditorCtrl::OnMouseLeaveEx()
{
    if (m_bSbHoverV || m_bSbHoverH)
    {
        m_bSbHoverV = false;
        m_bSbHoverH = false;
        Invalidate();
    }
}

BOOL CCodeEditorCtrl::OnSetCursor(const CPoint &pt)
{
    CPoint ptLocal = pt - GetClientRect().TopLeft();
    CRect rc;
    GetClientRect(&rc);
    // 滚动条区域、以及拖动滚动条期间，光标始终是箭头：
    // 拖动时指针很容易滑到正文上，此时不该切成 I-beam。
    const int kSbHit = kSbRestW + 6;
    if (m_bSbDragV || m_bSbDragH || (SbNeedV() && ptLocal.x >= rc.Width() - kSbHit) ||
        (SbNeedH() && ptLocal.y >= rc.Height() - kSbHit))
    {
        ::SetCursor(::LoadCursorW(NULL, (LPCWSTR)IDC_ARROW));
        return TRUE;
    }
    return SScintillaView::OnSetCursor(pt);
}
