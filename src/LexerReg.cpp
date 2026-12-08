#include "stdafx.h"
#include "LexerReg.h"

// 顺序与官方 lexer 源文件一致：先 ILexer.h，再 Scintilla.h，最后 lexlib 头。
// LexerModule.h 用到 ILexer 与 Sci_PositionU，但它自身并不包含这两个定义。
#include <ILexer.h>
#include <Scintilla.h>

// 注意包含顺序：Catalogue.h 依赖 LexerModule 类型
#include <LexerModule.h>
#include <Catalogue.h>

// 这些 LexerModule 全局对象由 src/lexers/*.cxx 定义（与 Scintilla 官方一致）
extern LexerModule lmPython;
extern LexerModule lmSQL;
extern LexerModule lmLua;
extern LexerModule lmBash;
extern LexerModule lmBatch;
extern LexerModule lmPowerShell;
extern LexerModule lmVB;
extern LexerModule lmVBScript;
extern LexerModule lmPerl;
extern LexerModule lmPascal;
extern LexerModule lmCss;
extern LexerModule lmMake;
extern LexerModule lmCmake;
extern LexerModule lmDiff;
extern LexerModule lmProps;
extern LexerModule lmMarkdown;


// ---- 扩展语言 lexer（由 tools/gen_langdef2.py 生成）----
extern LexerModule lmAU3;
extern LexerModule lmAda;
extern LexerModule lmAsm;
extern LexerModule lmAs;
extern LexerModule lmAsn1;
extern LexerModule lmBibTeX;
extern LexerModule lmCOBOL;
extern LexerModule lmCaml;
extern LexerModule lmCoffeeScript;
extern LexerModule lmConf;
extern LexerModule lmNncrontab;
extern LexerModule lmD;
extern LexerModule lmErlang;
extern LexerModule lmErrorList;
extern LexerModule lmFortran;
extern LexerModule lmF77;
extern LexerModule lmHaskell;
extern LexerModule lmLiterateHaskell;
extern LexerModule lmSrec;
extern LexerModule lmIHex;
extern LexerModule lmTEHex;
extern LexerModule lmInno;
extern LexerModule lmJSON;
extern LexerModule lmLatex;
extern LexerModule lmLISP;
extern LexerModule lmMSSQL;
extern LexerModule lmMatlab;
extern LexerModule lmOctave;
extern LexerModule lmMySQL;
extern LexerModule lmNimrod;
extern LexerModule lmNsis;
extern LexerModule lmPO;
extern LexerModule lmPOV;
extern LexerModule lmPS;
extern LexerModule lmR;
extern LexerModule lmRegistry;
extern LexerModule lmRuby;
extern LexerModule lmRust;
extern LexerModule lmTCL;
extern LexerModule lmTeX;
extern LexerModule lmVHDL;
extern LexerModule lmVerilog;
extern LexerModule lmYAML;
void RegisterExtraLexers()
{
    static bool s_bRegistered = false;
    if (s_bRegistered)
        return;
    s_bRegistered = true;

    // LexCPP / LexHTML（cpp、csharp、java、js、ts、json、html、xml、php）
    // 由 SOUI4 内置的 third-part/Scintilla 提供，这里只补充额外的语言。
    Catalogue::AddLexerModule(&lmPython);
    Catalogue::AddLexerModule(&lmSQL);
    Catalogue::AddLexerModule(&lmLua);
    Catalogue::AddLexerModule(&lmBash);
    Catalogue::AddLexerModule(&lmBatch);
    Catalogue::AddLexerModule(&lmPowerShell);
    Catalogue::AddLexerModule(&lmVB);
    Catalogue::AddLexerModule(&lmVBScript);
    Catalogue::AddLexerModule(&lmPerl);
    Catalogue::AddLexerModule(&lmPascal);
    Catalogue::AddLexerModule(&lmCss);
    Catalogue::AddLexerModule(&lmMake);
    Catalogue::AddLexerModule(&lmCmake);
    Catalogue::AddLexerModule(&lmDiff);
    Catalogue::AddLexerModule(&lmProps);
    Catalogue::AddLexerModule(&lmMarkdown);
    Catalogue::AddLexerModule(&lmAU3);
    Catalogue::AddLexerModule(&lmAda);
    Catalogue::AddLexerModule(&lmAsm);
    Catalogue::AddLexerModule(&lmAs);
    Catalogue::AddLexerModule(&lmAsn1);
    Catalogue::AddLexerModule(&lmBibTeX);
    Catalogue::AddLexerModule(&lmCOBOL);
    Catalogue::AddLexerModule(&lmCaml);
    Catalogue::AddLexerModule(&lmCoffeeScript);
    Catalogue::AddLexerModule(&lmConf);
    Catalogue::AddLexerModule(&lmNncrontab);
    Catalogue::AddLexerModule(&lmD);
    Catalogue::AddLexerModule(&lmErlang);
    Catalogue::AddLexerModule(&lmErrorList);
    Catalogue::AddLexerModule(&lmFortran);
    Catalogue::AddLexerModule(&lmF77);
    Catalogue::AddLexerModule(&lmHaskell);
    Catalogue::AddLexerModule(&lmLiterateHaskell);
    Catalogue::AddLexerModule(&lmSrec);
    Catalogue::AddLexerModule(&lmIHex);
    Catalogue::AddLexerModule(&lmTEHex);
    Catalogue::AddLexerModule(&lmInno);
    Catalogue::AddLexerModule(&lmJSON);
    Catalogue::AddLexerModule(&lmLatex);
    Catalogue::AddLexerModule(&lmLISP);
    Catalogue::AddLexerModule(&lmMSSQL);
    Catalogue::AddLexerModule(&lmMatlab);
    Catalogue::AddLexerModule(&lmOctave);
    Catalogue::AddLexerModule(&lmMySQL);
    Catalogue::AddLexerModule(&lmNimrod);
    Catalogue::AddLexerModule(&lmNsis);
    Catalogue::AddLexerModule(&lmPO);
    Catalogue::AddLexerModule(&lmPOV);
    Catalogue::AddLexerModule(&lmPS);
    Catalogue::AddLexerModule(&lmR);
    Catalogue::AddLexerModule(&lmRegistry);
    Catalogue::AddLexerModule(&lmRuby);
    Catalogue::AddLexerModule(&lmRust);
    Catalogue::AddLexerModule(&lmTCL);
    Catalogue::AddLexerModule(&lmTeX);
    Catalogue::AddLexerModule(&lmVHDL);
    Catalogue::AddLexerModule(&lmVerilog);
    Catalogue::AddLexerModule(&lmYAML);
}
