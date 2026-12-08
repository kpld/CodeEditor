# src/lexers

这里的 `.cxx` 文件来自 **Scintilla 3.6.5** 官方源码（tag `rel-3-6-5`）的 `lexers/` 目录，
与 SOUI4 内置的 `third_party/soui4/third-part/Scintilla` 版本一致。

SOUI4 内置的 Scintilla 只编译了 `LexCPP.cxx` 和 `LexHTML.cxx`，因此下面这些语言
需要额外引入：

| 文件 | 语言 | 注册名（`SCI_SETLEXERLANGUAGE`） |
| --- | --- | --- |
| LexPython.cxx | Python | `python` |
| LexSQL.cxx | SQL | `sql` |
| LexLua.cxx | Lua | `lua` |
| LexBash.cxx | Shell / Bash | `bash` |
| LexBatch.cxx | 批处理 | `batch` |
| LexPowerShell.cxx | PowerShell | `powershell` |
| LexVB.cxx | Visual Basic / VBScript | `vb` / `vbscript` |
| LexPerl.cxx | Perl | `perl` |
| LexPascal.cxx | Pascal / Delphi | `pascal` |
| LexCSS.cxx | CSS | `css` |
| LexMake.cxx | Makefile | `makefile` |
| LexCmake.cxx | CMake | `cmake` |
| LexDiff.cxx | Diff / Patch | `diff` |
| LexProps.cxx | INI / Properties | `props` |
| LexMarkdown.cxx | Markdown | `markdown` |

这些文件**没有做任何功能修改**，只在编译期通过 `src/LexerReg.cpp` 调用
`Catalogue::AddLexerModule()` 注册到 Scintilla 的 lexer 目录中。

许可证：HPND（Historical Permission Notice and Disclaimer），
详见 `third_party/soui4/third-part/Scintilla/License.txt`。

> 若将来升级 SOUI4 里的 Scintilla 版本，需要同步替换本目录下的 lexer 源码，
> 并检查 `lexlib/` 的接口是否有变化（主要是 `Accessor` / `StyleContext` / `OptionSet`）。

---

## 扩展（71 种语言）

后来又从**同一个 3.6.5 官方包**补了 22 个 `.cxx`，合计 37 个：

LexRuby / LexRust / LexYAML / LexAda / LexAsm / LexD / LexErlang / LexFortran /
LexHaskell / LexLisp / LexMatlab / LexR / LexTCL / LexVHDL / LexVerilog /
LexCOBOL / LexLaTeX / LexNsis / LexInno / LexCoffeeScript / LexNimrod / LexCaml。

另有 8 种语言**不新增源码**，直接复用已有 lexer 并单独配关键字表：
Go / Swift / Kotlin / Scala / Dart / Protocol Buffers（复用 `cpp`）、
TOML（复用 `props`）、SVG（复用 `xml`）。

生成方式见 `tools/gen_langdef.py`：从 `SciLexer.h` 读 `SCE_*` 常量值，
从每个 `.cxx` 提取实际用到的常量，按样式名启发式映射到 `ELangRole`，
自动生成 `SLangStyle[]`、关键字表、`g_langs[]` 条目与二级分组菜单。
**手工微调过的行**（重新生成后要再改回来）：`s_yamlStyles` 里的
`SCE_YAML_IDENTIFIER → ROLE_ATTRIBUTE`（让 YAML 键名有颜色）。

许可证：与官方一致，HPND。

---

## 第二档（+15 种）

从同一个 3.6.5 包再补 14 个 `.cxx`（`LexHex.cxx` 一个文件含 srec/ihex/tehex 三个模块）：
LexConf / LexRegistry / LexPO / LexErrorList / LexHex / LexBibTeX / LexTeX /
LexMSSQL / LexMySQL / LexAsn1 / LexAU3 / LexCrontab / LexPS / LexPOV / LexJSON。

- `LexJSON.cxx` 用于把已有 JSON 条目从复用 `cpp` 换成官方独立 lexer（不算新增语言）。
- 生成器换成 `tools/gen_langdef2.py`（全量重生成，前置是 25 条原始备份 + 项目内 `.cxx` 就位）。
- **手工配色**已在生成器里固化为 `ERRORLIST_ROLE_FIX` / `HEX_ROLE_FIX`：这两个 lexer 的
  `SCE_*` 命名不含 keyword/string/number 等词，启发式会把它们全映射到 `ROLE_DEFAULT`，
  不手工指定就完全看不出高亮。
- 扩展名冲突：`.conf` 归 INI、`.inc` 归 Pascal；Apache/Nginx 配置靠 `.htaccess` 与
  `nginx.conf`/`httpd.conf`/`apache2.conf` 等**特殊文件名**识别。

---

## 方案 A：Zig / Vue / Dart（不升级 Scintilla）

三者都**不新增 lexer 源码**，只复用已有 lexer + 关键字表：
- Zig → `cpp`、Dart → `cpp`（原有条目，本轮增强关键字）、Vue SFC → `hypertext`。
- Vue 单独生成 `s_vueStyles`：从 `SciLexer.h` 提取 `SCE_H_` / `SCE_HJ_` / `SCE_HJA_` /
  `SCE_HB_` / `SCE_HBA_` / `SCE_HP_` / `SCE_HPA_` / `SCE_HPHP_` 共 111 个样式号。
  **必须排除 `SCE_HA_*`（Haskell）和 `SCE_HEX_*`（固件 HEX）**——它们前缀撞车且样式号
  与 HTML 家族重叠（0..22 / 0..127），混进去会把配色搞乱。
- `.vue` 原本归 HTML 条目，已让给 Vue；`.zon` 归 Zig。
- 已知限制：`{{ }}` 插值、Vue 指令、`<style>` 内 CSS 没有独立着色。
