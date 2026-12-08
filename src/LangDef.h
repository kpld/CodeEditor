#pragma once

#include <windows.h>
#include <vector>

// ===========================================================================
// 语义角色：把不同 lexer 的样式号（SCE_*）归一到统一的配色角色，
// 这样切换浅色/深色配色时只需要换一张角色 -> 颜色的表。
// ===========================================================================
enum ELangRole
{
    ROLE_DEFAULT = 0,
    ROLE_COMMENT,      // 块注释 / 行注释
    ROLE_COMMENTDOC,   // 文档注释
    ROLE_KEYWORD,      // 关键字
    ROLE_KEYWORD2,     // 次级关键字 / 内建函数
    ROLE_TYPE,         // 类型
    ROLE_NUMBER,       // 数字
    ROLE_STRING,       // 字符串
    ROLE_CHAR,         // 字符 / 转义
    ROLE_OPERATOR,     // 运算符
    ROLE_PREPROC,      // 预处理指令
    ROLE_FUNCTION,     // 函数名 / 类名
    ROLE_VARIABLE,     // 变量 / 参数
    ROLE_CONSTANT,     // 常量 / 内建值
    ROLE_TAG,          // 标签
    ROLE_ATTRIBUTE,    // 属性
    ROLE_ENTITY,       // 实体
    ROLE_HEADING,      // 标题
    ROLE_LINK,         // 链接
    ROLE_ERROR,        // 错误（未闭合字符串等）
    ROLE_ADDED,        // diff 新增行
    ROLE_REMOVED,      // diff 删除行
    ROLE_COUNT
};

struct SLangStyle
{
    int        nStyle;   // SCE_* 样式号
    ELangRole  eRole;    // 语义角色
    bool       bBold;
    bool       bItalic;
};

struct SLangDef
{
    const wchar_t*    pszId;      // 语言标识，如 L"cpp"
    const wchar_t*    pszName;    // 显示名，如 L"C/C++"
    const wchar_t*    pszExts;    // 关联扩展名，分号分隔，如 L".cpp;.h"
    const wchar_t*    pszFileNames; // 特殊文件名（小写、分号分隔），如 L"makefile;cmakelists.txt"
    const char*       pszLexer;   // SCI_SETLEXERLANGUAGE 使用的 lexer 名；NULL 表示纯文本
    const char*       pszKeywords[9]; // 关键字表（索引对应 SCI_SETKEYWORDS 的 set 号）
    const SLangStyle* pStyles;
    int               nStyleCount;
    const char*       pszLineComment;  // 行注释符，NULL 表示不支持
    const char*       pszBlockStart;   // 块注释起始，NULL 表示不支持
    const char*       pszBlockEnd;
    bool              bAutoIndent;     // 换行后是否自动继承缩进
};

namespace Lang
{
// 语言表
int             GetCount();
const SLangDef* Get(int nIndex);
int             GetTextIndex();

// 查找：未匹配时返回纯文本语言的下标
int FindById(const wchar_t* pszId);
int FindByFileName(const wchar_t* pszFileName);
} // namespace Lang
