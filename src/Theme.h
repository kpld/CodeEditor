#pragma once

#include "LangDef.h"

// 窗口外框（标题栏 / 菜单栏 / 工具栏 / 标签栏 / 状态栏）的配色
struct SChrome
{
    COLORREF crWindow;  // 标题栏、菜单栏、工具栏、状态栏底色
    COLORREF crContent; // 内容区（标签页、编辑区）底色
    COLORREF crBorder;  // 窗口边框
    COLORREF crText;    // 主文字（标题、菜单、标签）
    COLORREF crTextDim; // 次要文字（状态栏）
};

// 编辑器配色方案（浅色 = Notepad++ 默认风格，深色 = 常用暗色风格）
struct STheme
{
    const wchar_t* pszName;
    bool     bDark;
    COLORREF crBack;          // 编辑区背景
    COLORREF crDefault;       // 默认前景
    COLORREF crMarginBack;    // 行号栏背景
    COLORREF crMarginFore;    // 行号栏文字
    COLORREF crCaretLine;     // 当前行背景
    COLORREF crSelectionBack; // 选区背景
    COLORREF crCaret;         // 光标
    COLORREF crRole[ROLE_COUNT];
    SChrome  chrome;          // 窗口外框配色
};

namespace Theme
{
enum
{
    LIGHT = 0,
    DARK  = 1,
};

const STheme& Get(int nIndex);
int           GetCount();
} // namespace Theme
