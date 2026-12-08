#pragma once

/**
 * 把 src/lexers 下引入的 Scintilla lexer（Python/SQL/Lua/Shell/...）注册进
 * Scintilla 的 lexer 目录，供 SCI_SETLEXERLANGUAGE 按名称查找。
 * 必须在创建任何编辑器控件之前调用一次。
 */
void RegisterExtraLexers();
