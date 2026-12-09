# CodeEditor

[English](README.md) | 中文

基于 **SOUI4** 界面框架 + **Scintilla** 编辑引擎实现的跨平台代码编辑器（Windows / Linux / macOS），界面布局参考 Notepad++
（菜单栏 / 工具栏 / 多标签页 / 状态栏）。

![CodeEditor 主窗口——深色主题](screenshots/main-dark.png)

界面结构：

```
┌──────────────────────────────────────────────────────────────┐
│ CodeEditor — main.cpp - CodeEditor            ─  □  ×        │ 标题栏
├──────────────────────────────────────────────────────────────┤
│ 文件(F) 编辑(E) 搜索(S) 视图(V) 语言(L) 编码(N) 帮助(H)      │ 菜单栏
├──────────────────────────────────────────────────────────────┤
│ [新建][打开][保存] │ [撤销][重做] │ [剪切][复制][粘贴] │ ...  │ 工具栏
├──────────────────────────────────────────────────────────────┤
│ ┌ main.cpp ×┐ ┌ lang.h ┐ ┌ notes.md ┐                        │ 标签页
│ │  1  #include <stdio.h>                                     │
│ │  2  int main()                                             │ 编辑区
│ │  3  {                                                     │
├──────────────────────────────────────────────────────────────┤
│ 行 3, 列 5   选中 0   长度 128        UTF-8  CRLF  C/C++  INS  100% │ 状态栏
└──────────────────────────────────────────────────────────────┘
```

## 截图

代码折叠（浅色主题）：

![代码折叠——浅色主题](screenshots/folding.png)

查找对话框与转到行对话框：

![查找对话框](screenshots/find.png)

![转到行对话框](screenshots/goto-line.png)

## 1. 目录结构

```
CodeEditor/
├─ CMakeLists.txt              顶层构建脚本（把 soui4 作为源码依赖引入）
├─ build.bat                   一键构建脚本
├─ src/
│  ├─ App.cpp                  程序入口：SApplication / SAppCfg 初始化
│  ├─ MainWnd.h/.cpp           主窗口：布局初始化、文档与标签页、配置与会话
│  ├─ MainWnd_Cmd.cpp          命令分发（菜单 / 工具栏 / 快捷键统一入口）
│  ├─ CodeEditorCtrl.h/.cpp    ★ 编辑器控件：继承 SScintillaView，负责语言与配色
│  ├─ LangDef.h/.cpp           ★ 72 项语言定义（71 种高亮）：扩展名 → lexer + 关键字 + 样式表
│  ├─ Theme.h/.cpp             浅色 / 深色两套配色（按“语义角色”取色）
│  ├─ Document.h/.cpp          文档模型：路径 / 编码 / 换行符 / 修改状态
│  ├─ EncodingUtil.h/.cpp      BOM 检测、UTF-8/ANSI/UTF-16 互转、换行符处理
│  ├─ FindReplaceDlg.h/.cpp    查找 / 替换对话框
│  ├─ InputDlg.h/.cpp          通用输入框（“转到行”使用）
│  ├─ LexerReg.h/.cpp          ★ 把额外 lexer 注册进 Scintilla 的 lexer 目录
│  ├─ AboutWnd.h               ★ 全平台自绘关于窗口（SOUI，跟随应用亮/暗主题）
│  ├─ TabCtrlEx.h              标签控件派生类：暴露基类 protected 的命中测试接口
│  ├─ I18n.h/.cpp              中英翻译器接入（语言切换、ini 配置）
│  ├─ CodeEditor.rc / app.ico  Windows 资源脚本与 exe 图标
│  ├─ ids.h                    控件 ID / 命令 ID（与 uires 中的 id 一一对应）
│  └─ lexers/                  从 Scintilla 3.6.5 引入的 lexer 源码（见该目录说明）
├─ uires/                      SOUI 资源（纯文本，无二进制图片）
│  ├─ uires.idx                资源索引
│  ├─ layout/                  主窗口 + 两个对话框 + 关于窗口布局
│  ├─ smenu/                   9 个菜单文件（7 个菜单栏下拉菜单 + 标签右键 / 列表菜单）
│  ├─ values/                  颜色 / 皮肤 / 字符串
│  ├─ lang/                    中英语言表（lang_zh.xml / lang_en.xml）
│  ├─ svg/                     工具栏图标（SVG，运行时由 nanosvg 栅格化）
│  ├─ image/ / uidef/          其它资源与 UI 定义
├─ tools/                      自检脚本（verify_*.py，PrintWindow 抓图做像素级验证）
├─ .github/workflows/          三个手动触发的 CI 工作流（见 §3）
└─ soui4/                      SOUI4 源码仓库（构建时获取，不随本仓库发布，见 §2）
   └─ swinx/                   SOUI4 的跨平台兼容层（子模块）
```

## 2. 依赖

| 依赖 | 说明 |
| --- | --- |
| SOUI4 | 已放在 `soui4/`（含 `swinx/`）。若缺失：见下方「获取 SOUI4」 |
| Scintilla | SOUI4 自带 `third-part/Scintilla`（已内置 LexCPP / LexHTML） |
| 编译器 | Windows: VS 2019/2022 + Win SDK；Linux/macOS: GCC/Clang + CMake ≥ 3.16、Ninja |

### 获取 SOUI4（跨平台）

```bash
git clone https://github.com/soui4/soui.git soui4
cd soui4
# 官方 soui4 当前 gitlink 指向一个已被重写历史删除的 swinx 提交，
# 所以不要直接 submodule update；手动拉 swinx 官方 master：
rm -rf swinx
git init swinx
git -C swinx remote add origin https://github.com/soui4/swinx.git
git -C swinx fetch --depth 1 origin master
git -C swinx checkout FETCH_HEAD
```

本地 `soui4/` 当前固定在 soui4 `438cea2`（2026-11-19）+ swinx `23e62b1`（2026-11-19）。
官方新版已经吸收 HexEditor 原先维护的全部本地补丁（SPanel 滚动节流、shostwnd 最大化、
菜单制表符、Skia 下划线、GDI 字体转换、swinx 的 MIIM_FTYPE），因此 CodeEditor 不再需要 `patches/`。

## 3. 构建

### Windows

```bat
build.bat            :: 默认 Release
build.bat Debug
```

`build.bat` 用 **Ninja** 生成器 + 手动构造的 MSVC 环境（INCLUDE/LIB/PATH）来构建，
不依赖 CMake 的注册表探测，因此在 VS 装在非默认路径（本机 `C:\VS2022`）、
或 `reg.exe` 被安全策略拦截的环境下也能稳定编译。

> 脚本顶部的 `VSDIR / VCVER / SDKVER` 对应本机安装（`C:\VS2022`、MSVC `14.44.35207`、
> Windows SDK `10.0.26100.0`）；换机器时按注释修改即可。

产物：`build\bin\CodeEditor.exe`（Ninja 是单配置生成器，Debug/Release 输出同一路径），
同目录下有 `soui4.dll`、`render-skia.dll`、`imgdecoder-stb.dll`、`soui-sys-resource.dll`、`uires\`。

也可以手动构建（在已配好 MSVC 环境的命令行里）：

```bat
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target CodeEditor -j 8
```

> SOUI4 自带的示例 / 游戏 / 工具在顶层 `CMakeLists.txt` 里已经关掉（`SOUI_BUILD_DEMOS=OFF` 等），
> 只编译框架本身，能省掉大量编译时间。

### Linux（Debian / Ubuntu）

```bash
sudo apt-get update
sudo apt-get install -y ninja-build cmake pkg-config \
  libxcb1-dev libxcb-render0-dev libgl1-mesa-dev libglu1-mesa-dev \
  freeglut3-dev uuid-dev libasound2-dev libfontconfig1-dev \
  libfreetype-dev libxkbcommon-dev libdbus-1-dev

cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target CodeEditor -j$(nproc)
./build/bin/CodeEditor
```

ARM64 需要额外加 `-DPNG_HARDWARE_OPTIMIZATIONS=OFF`。
Linux 后端是 X11/XCB，Wayland 下需要 XWayland。系统资源走 `soui-sys-resource.zip`，
构建后会自动拷到 `build/bin/`。

### macOS

```bash
brew install cmake ninja pkgconf glfw glew
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DPNG_HARDWARE_OPTIMIZATIONS=OFF
cmake --build build --target CodeEditor -j$(sysctl -n hw.ncpu)
```

### 已有 CI

`.github/workflows/` 下有 Windows x86_64、Linux x86_64/arm64 三个手动触发工作流，
都会从官方仓库重新拉最新 soui4 + swinx 再编译（不依赖提交里自带的 `soui4/` 副本）。

### 跨平台适配的改动点

| 位置 | 做法 |
| --- | --- |
| `CMakeLists.txt` | `project(... LANGUAGES C CXX)`；`WIN32` 选项、`.rc` 按平台开关；非 Windows 补 `swinx/include`；不再硬编码 `WCHAR_SIZE=2` |
| `App.cpp` | 非 Windows 提供 `main()`，手写 UTF-8→UTF-32 argv；系统资源 Windows 走 DLL、其他平台走 zip；路径分隔符兼容 `\` 与 `/` |
| `EncodingUtil.cpp` | Windows 继续用系统宽字符 API；POSIX 下 `wchar_t` 是 UTF-32，改为手写 UTF-8↔UTF-32，并显式解/编 UTF-16 代理对 |
| `MainWnd_Cmd.cpp` | `explorer.exe /select,` → `xdg-open` 打开所在目录；关于框全平台统一用 `AboutWnd.h` 自绘（SVG 图标），正文用生成器保存以便语言切换后重建 |
| `LexCaml.cxx` | swinx 没有 `IsDBCSLeadByteEx`，按 Shift-JIS/GBK/EUC-KR/Big5 首字节范围自行判断 |
| `MainWnd.cpp` | Segoe MDL2 Assets 在 Linux 无字形，启动时换成通用 Unicode 符号 |
| `uires/` | 新增 `about.xml` + `XML_ABOUT` 资源项 + 对话框按钮皮肤 |

## 4. 功能

**文件**：新建 / 打开 / 重新载入 / 保存 / 另存为 / 全部保存 / 关闭 / 关闭全部 / 关闭其他 /
打开所在目录；退出时保存会话，下次启动自动恢复上次打开的文件。
从资源管理器拖一个或多个文件到窗口即可打开（复用 `OpenFile()`，已打开的自动切标签、
目录忽略）。`DragAcceptFiles`/`WM_DROPFILES` 在 Windows 与 swinx 非 Windows 平台
均有实现，无需条件编译。

**编辑**：撤销 / 恢复 / 剪切 / 复制 / 粘贴 / 全选；复制当前行、删除当前行、当前行上移下移；
切换行注释、块注释；大小写转换；增减缩进；清理行尾空格。

**搜索**：查找 / 替换（支持区分大小写、全字匹配、正则表达式、循环查找）、查找下一个/上一个、
转到行、标记全部匹配。

**视图**：显示行号、显示工具栏、显示状态栏、显示折叠栏、自动换行、显示空白字符、显示缩进参考线、高亮当前行、
放大 / 缩小 / 恢复缩放、浅色 / 深色配色（标题栏、菜单栏、工具栏、标签栏、状态栏和编辑区一起切换）、
最大化 / 还原。最大化走**手动最大化到显示器工作区**（见 §6.10），不进原生 zoom 态，
状态栏不会被任务栏遮挡。

**代码折叠**：行号右侧的折叠栏按语法层级显示 +/− 空心小方块（展开为 −、收起为 +），
点击方块即可折叠/展开该块；「视图」菜单提供折叠当前块、全部折叠、全部展开。
折叠层级由 lexer 在着色时顺带算出，C/C++ 还额外开启了注释块、预处理指令、
`} else {` 三类折叠点。

**编码**：可读写 UTF-8（含/不含 BOM）、ANSI（本地代码页）、UTF-16 LE/BE；
换行符可在 CRLF / LF / CR 之间转换。

**语言高亮**（71 种 + 纯文本，全部走 Scintilla lexer）：

| 分组 | 语言 |
| --- | --- |
| 常用 | C/C++、C#、Java、JavaScript、TypeScript、Go、Rust、Zig、Swift、Kotlin、Scala、Dart、Python、Ruby、PHP、Perl、Lua、R、MATLAB |
| 系统 / 脚本 | Shell(Bash)、批处理、PowerShell、Visual Basic、Tcl/Tk、Erlang、Haskell、Lisp/Scheme、OCaml、Nim、D、Ada、Fortran、COBOL、Pascal/Delphi、汇编、AutoIt、Crontab |
| Web / 标记 | HTML、XML、SVG、CSS、JSON、YAML、Markdown、CoffeeScript、LaTeX/TeX、Vue SFC |
| 数据 / 配置 | SQL、INI、TOML、Protocol Buffers、Diff/Patch、Makefile、CMake、NSIS、Inno Setup |
| 硬件 / 固件 | Verilog、VHDL、Intel HEX、Motorola S-record |
| 文档 / 方言 / 其它 | BibTeX、TeX、T-SQL、MySQL 方言、PostScript、POV-Ray |
| 数据 / 配置（增补） | Apache/Nginx 配置、Windows 注册表、gettext PO、编译错误列表、ASN.1 |

其中 Go / Swift / Kotlin / Scala / Dart / Protocol Buffers 复用 `cpp` lexer，
TOML 复用 `props`、SVG 复用 `xml`（各自单独配关键字表），其余都有独立 lexer。
JSON 已从复用 `cpp` 换成官方独立的 LexJSON。第二档 15 种里 Intel HEX 与 S-record 共用 `LexHex.cxx`
（一个文件含 3 个 LexerModule），两张表共用一份样式映射。
lexer 源码统一取自 **Scintilla 3.6.5 官方包**（`SciLexer.h` 与 SOUI4 内置版本逐字节一致），
详见 `src/lexers/README.md`；语言菜单 `uires/smenu/menu_language.xml` 由
`tools/gen_langdef2.py` 按 LangDef 表生成（该脚本未随仓库发布）。

**Zig / Vue / Dart 的实现说明**（不升级 Scintilla，复用现有 lexer）：
Zig 与 Dart 使用 `cpp` lexer + 各自的关键字表；Vue SFC 使用 `hypertext` lexer，
并单独生成 `s_vueStyles`（111 个样式常量，覆盖 `SCE_HJ_*` 等内嵌 JavaScript 样式号，
现有 `s_htmlStyles` 只有 26 个 `SCE_H_*`，不含内嵌脚本）。
因此 `<script>` 里的 JS 能正常上色；但 `{{ }}` 插值、`v-if` 等指令仍按普通属性处理，
`<style>` 段也没有独立 CSS 着色——这是复用 lexer 方案的固有限制，
要更精细需走容器模式自写着色器或 tree-sitter。

打开文件时按扩展名（以及 `Makefile` / `CMakeLists.txt` 这类特殊文件名）自动识别语言，
也可以在「语言」菜单里手动切换。**语言菜单按上表做了二级分组**——72 项平铺会超出屏幕，
SOUI 的菜单不会自动分列。

## 5. 快捷键

| 快捷键 | 功能 | 快捷键 | 功能 |
| --- | --- | --- | --- |
| Ctrl+N | 新建 | Ctrl+S | 保存 |
| Ctrl+O | 打开 | Ctrl+Shift+S | 另存为 |
| Ctrl+W | 关闭当前标签 | Ctrl+Tab / Ctrl+Shift+Tab | 下一个 / 上一个标签 |
| Ctrl+F | 查找 | Ctrl+H | 替换 |
| Ctrl+G | 转到行 | F3 / Shift+F3 | 查找下一个 / 上一个 |
| Ctrl+D | 复制当前行 | Ctrl+L | 删除当前行 |
| Ctrl+Q | 切换行注释 | Ctrl+` | 恢复默认缩放 |

其余编辑快捷键（Ctrl+Z/Y/X/C/V/A、Ctrl+滚轮缩放）由 Scintilla 引擎原生处理。

## 6. 实现要点

### 6.1 为什么用 `SScintillaView` 而不是 `ScintillaWnd`

SOUI4 的 `controls.extend` 提供两种接入方式：

- `ScintillaWnd`：把 Scintilla 包成真实 HWND 子窗口；
- `SScintillaView`：**无窗口（headless）** 的 Scintilla 引擎，直接在 SOUI 的渲染目标上绘制，
  鼠标/键盘/IME/滚动条事件由控件转发给引擎。

多标签编辑器用后者更合适：每个标签页只是一个普通 `SWindow` 页面，不存在原生子窗口的
z-order、裁剪、焦点问题，也不会因为标签页数量增加而堆积 HWND。

`CCodeEditorCtrl` 继承 `SScintillaView`，只做三件事：

1. 用 `SendEditor(SCI_*)` 配置语言与样式；
2. 处理 `SCN_*` 通知（光标位置、行数变化、修改状态）；
3. 补充查找替换、行编辑、快捷键等编辑器级操作。

### 6.2 语言与配色：样式号 → 语义角色

不同 lexer 的样式号（`SCE_*`）含义各不相同，但都可以归到一组**语义角色**
（默认文本 / 注释 / 关键字 / 数字 / 字符串 / 运算符 / 预处理 / 标签 / 属性 …）。

- `LangDef.cpp` 为每种语言提供 `(样式号, 角色, 粗体, 斜体)` 表；
- `Theme.cpp` 提供「角色 → 颜色」的映射（浅色、深色两套）；
- 切换语言或配色时重新遍历一遍样式表即可，无需为每种语言单独写一套配色。

### 6.3 内置之外的 59 个 lexer 模块怎么来的

SOUI4 内置的 Scintilla 只编译了 `LexCPP` 和 `LexHTML` 两个 lexer（对应 C 系、HTML/XML/PHP）。
其余语言从 **Scintilla 3.6.5 官方源码**（与内置版本一致）引入到 `src/lexers/`
（52 个 `.cxx` 文件、共 59 个 LexerModule），
并在 `LexerReg.cpp` 里通过 `Catalogue::AddLexerModule()` 注册：

```cpp
extern LexerModule lmPython;
Catalogue::AddLexerModule(&lmPython);
```

注册发生在 `WinMain` 里、创建任何编辑器控件之前，之后 `SCI_SETLEXERLANGUAGE("python")`
就能找到它。这样既没有改动 SOUI4 的第三方代码，也不用重新编译整个 Scintilla。

**新增一种语言**只需要三步：把 lexer 的 `.cxx` 放进 `src/lexers/`、在 `LexerReg.cpp` 里注册、
在 `LangDef.cpp` 的表里加一行（并同步 `uires/smenu/menu_language.xml` 里的菜单项）。

### 6.4 编码与换行符

编辑器内部统一使用 **UTF-8**：

- 打开文件：按 BOM 判断 UTF-8/UTF-16，无 BOM 时校验 UTF-8 合法性，非法则按本地代码页（GBK）解码；
- 保存文件：按文档记录的编码把 UTF-8 转回去，UTF-8 BOM / UTF-16 会自动补 BOM；
- 换行符：加载时统计并记录，新建行按记录的换行符插入，「编码」菜单可整体转换（`SCI_CONVERTEOLS`，保留撤销栈）。

### 6.5 界面资源

`uires` 全部是文本文件，没有任何二进制图片：

- 工具栏图标是一张 `240x20` 的 SVG，横向排 12 个 `20x20` 图标（尺寸对齐 HexEditor；
  描边加粗到 2 保证清晰），用 `<imglist src="svg:tb_icons" states="12"/>` 切成 12 个状态；
  按钮用扁平皮肤 `skin_tb_btn`（默认无底、hover 才出现浅蓝底）；
- **标题栏应用图标用 SVG**（`svg/app_icon.svg` + `skin_app_icon` 皮肤 + `<img>`），不用 `<icon>`：
  `<icon>` 内部是 HICON + `DrawIconEx`，在 **Skia 渲染目标**下画不出来（HexEditor 用 GDI 渲染才正常）。
  任务栏 / Alt-Tab 图标仍由 `<SOUI smallIcon="ICON_APP:16">` 的 ico 提供，不受影响。
- **exe 文件图标**（资源管理器里看到的）来自内嵌的 `src/CodeEditor.rc`：
  ```rc
  #define IDI_APPICON 101        // 必须写成数字 ID，见下
  IDI_APPICON ICON "app.ico"
  ```
  这里的 `#define` **不能省**。rc.exe 对未定义的标识符不报错，而是把它当成**字符串资源名**，
  于是 `RT_GROUP_ICON` 组的 id 变成字符串而不是数字——**Explorer 只认数字 ID 最小的图标组**，
  字符串名的组会被忽略，结果就是"换了 ico 但资源管理器里还是老图标"。
  改完 ico 后还要 `touch src/CodeEditor.rc` 才会重编（构建系统不把 .rc 引用的 .ico 当依赖），
  并刷新系统图标缓存：`ie4uinit.exe -show`。
- 标签页用 `focusable="0"` 去掉键盘焦点虚线框；
- 窗口按钮、滚动条、标签页、复选框等使用 `soui-sys-resource` 提供的系统皮肤；
- 颜色、字体、间距都在 XML 里，改样式不需要重新编译。

### 6.6 布局要点（三个容易踩的坑）

这几处如果写错，界面会「看起来正常但内容全空」，排查时容易误以为是渲染问题：

1. **主窗口最外层 vbox 必须 `size="-2,-2"`。**
   SOUI 的线性布局只有当容器自身尺寸**不是** `wrap-content`（`-1`）时才会按 `weight`
   分配剩余空间（见 `SLinearLayout.cpp` 里 `size != SIZE_WRAP_CONTENT` 的判断）。
   最外层 `<window layout="vbox">` 若不写 size，高度是包裹内容，`weight="1"` 的标签页
   就分不到高度，状态栏会被顶到工具栏正下方、编辑区整块消失。

2. **标签页 `<page>` 必须 `layout="vbox"`，且编辑器 `size="-2,0" weight="1"`。**
   `STabCtrl::InsertItem` 只保证 page 本身 match-parent；page 内部若无布局管理器，
   无尺寸的 `<codeeditor>` 会被摆成 `0x0`——文本其实已经进了 Scintilla 引擎
   （状态栏「长度」有值），但控件不绘制，屏幕上就是一片空白。

3. **对话框同样要显式撑满。** 对话框的 `<root><window layout="vbox">` 也必须
   `size="-2,-2"`；内容区 `<window layout="vbox" weight="1">` 要补 `size="-2,0"`
   （填宽 + 垂直权重）。否则内容区宽度按 wrap 收缩：`<edit>` 被压成 0 宽（看不到输入框）、
   按钮行的 `weight` 占位符也失效（按钮不右对齐）。这个坑在内容少的小对话框里最明显。

### 6.7 代码折叠的实现

Scintilla 的折叠是「lexer 算层级 + 引擎按层级画标记」两段式，不需要自己算缩进：

1. `SCI_SETPROPERTY("fold", "1")` 打开 lexer 折叠。**必须在 `SCI_COLOURISE` 之前设置**，
   因为折叠层级是在着色过程中顺带写进每行的 fold level 里的。
   C/C++ 还可加 `fold.comment` / `fold.preprocessor` / `fold.at.else`。
2. 折叠栏用 margin 2（0 号留空、1 号行号），
   `SCI_SETMARGINMASKN(2, SC_MASK_FOLDERS)` 让这个 margin 只画折叠标记，
   `SCI_SETMARGINSENSITIVEN(2, TRUE)` 才能收到点击。
3. 7 个 `SC_MARKNUM_FOLDER*` 标记类型用 `SCI_MARKERDEFINE` 定义；
   标记位置完全由引擎按 fold level 自动决定，**不需要 `SCI_MARKERADD`**。
4. 点击折叠：`SCN_MARGINCLICK` 里判断 `scn.margin == 2`，
   再 `SCI_TOGGLEFOLD(SCI_LINEFROMPOSITION(scn.position))`。

两个实测踩到的点：

- **`SCI_SETAUTOMATICFOLD` 不要带 `SC_AUTOMATICFOLD_CLICK`**。带了之后引擎会自己处理
  点击切换，再叠加 `SCN_MARGINCLICK` 里手写的切换，一次点击会来回折两次（等于没反应）。
  这里只用 `SHOW | CHANGE`，点击完全交给自己处理。
- **标记颜色必须和折叠栏底色拉开对比**。一开始用「行号文字色 `#808080` 填充 + 行号栏底色
  `#F0F0F0` 做符号」，8px 的小方块在浅灰底上几乎看不见，看起来像"折叠没生效"
  （当时是靠把标记临时改成纯红才确认它其实一直在画）。
- **方块标记的取色规则和箭头不一样**（见 `src/LineMarker.cxx` 的 `DrawBox`）：
  - `SC_MARK_BOXPLUS` / `BOXMINUS`：`fore` 是**方块填充**，`back` 既是**1px 描边**也是 **+/- 符号**；
  - `SC_MARK_VLINE` / `LCORNER` / `TCORNER`：用 `back` 画线。
  所以不能像箭头那样 fore/back 取同色——否则符号和填充同色，方块就成了一个纯色块。
- **方块做成「空心」的办法**：Scintilla 的标记颜色没有 alpha 通道，做不到真正透明，
  于是让填充色 `fore = 折叠栏底色`（`th.crMarginBack`），描边和符号 `back = 深灰 #606060`
  （深色主题 `#A8A8A8`），连线也用同一个深灰。视觉上就是「底色透出来的空心方块 + 深色 +/−」。
- 折叠栏宽度按 `SCI_TEXTHEIGHT` 推算（`行高 × 0.85`，最小 12px），
  缩放时要在 `ZoomIn/ZoomOut/ZoomReset` 里同步刷新。

### 6.8 浅色 / 深色配色覆盖整个窗口

配色分两层：

- **编辑器内部**（背景、语法高亮、行号栏、当前行、选区、折叠标记）由 `STheme` 驱动，
  `CCodeEditorCtrl::ApplyTheme()` 一次性下发到 Scintilla。
- **窗口外框**（标题栏、菜单栏、工具栏、标签栏、状态栏）由 `STheme::chrome` 驱动，
  `CMainWnd::ApplyChromeTheme()` 在启动时和切换配色时统一刷新。

外框刷新的几个要点：

- 纯 `<window>` 的底色是 `SWindow::OnEraseBkgnd` 用 `colorBkgnd` 填的，
  所以运行时 `SetAttribute(L"colorBkgnd", L"#RRGGBB")` 就能立即改色（`ATTR_COLOR` 自带重绘）。
  注意 `SWindow::OnPaint` 本身不填背景——早前误以为 `colorBkgnd` 不生效，其实是测试用例把高度写成了 0。
- 菜单项的文字色写死在 `<btnstyle colorText>` 里、不会从 menubar 继承，
  所以要遍历 menubar 的子窗口逐个 `SetAttribute`。`SMenuBar::GetMenuItem()` 是 protected，
  用通用的 `GetWindow(GSW_FIRSTCHILD)` / `GetWindow(GSW_NEXTSIBLING)` 遍历即可。
- **工具栏图标 / 标题栏窗口按钮 / 标签页** 是皮肤，深色下必须换成浅色版本，
  用 `SetAttribute(L"iconSkin"/L"skin"/L"tabSkin", L"...")` 切（这些属性都是 `ATTR_SKIN(..., TRUE)`）：
  - `svg/tb_icons_dark.svg`：工具栏图标，描边 `#3C3C3C` → `#D4D4D4`；
  - `svg/btn_{min,max,restore,close}_dark.svg`：窗口按钮，3 态（normal/hover/push），
    关闭按钮的 hover/push 带红底（`#E81123` / `#C50F1F`）；
  - `skin_tab_dark` / `skin_tabpage_dark`：`colorrect` 皮肤，选中态走 `PushDown`
    （`STabCtrl::OnPaint` 里 `i == m_nCurrentPage` 时 `dwState = WndState_PushDown`）。

仍未覆盖的部分：下拉菜单弹窗、滚动条、对话框（`dlg_find` / `dlg_input`）仍用系统浅色皮肤，
因为它们取自 `soui-sys-resource.dll`，SOUI 虽然有 `soui-sys-resource-dark` 资源目录，
但换整套系统皮肤需要重新加载系统资源包并重建窗口，属于另一件事。

> **菜单皮肤只在启动时重建一次，运行中切主题不再动菜单。**
> 原因：`SMenuBar::PopMenu()` 里 `m_pHostMenu->m_pNowMenu` 是「正在弹菜单」的状态位，
> 菜单会话期间若把 SMenuEx 窗口销毁/重建（`DestroyMenu()+LoadMenu2()`），
> 会把 `PopMenu` 的状态搞坏 —— 之后每次点击都会在入口
> `if (m_pNowMenu != NULL) return 0;` 直接返回，**菜单再也弹不出来，只能重启**。
> 所以 `RebuildMenuSkins()` 只在 `OnInitDialog` 里调一次（那时菜单窗口还没显示过，安全）。
> 代价：运行中切换主题后，下拉菜单的配色要**下次启动**才跟着变；
> 标题栏/菜单栏/工具栏/标签栏/状态栏/编辑区/检查器都是即时切换的。

### 6.9 关于窗口：全平台自绘 + 边框阴影 + 多语言

**全平台统一用 SOUI 自绘 `CAboutWnd`**（`src/AboutWnd.h`），不再因平台走不同实现。
原因：Windows 原生 `MessageBoxIndirectW` 只认**系统级**深色模式，跟随不了编辑器
自己的亮/暗主题；而 Linux/macOS 的 swinx 根本没有 `MessageBoxIndirect`。
统一自绘后，主题、多语言、外观在三端完全一致。

- **边框和阴影**：`about.xml` 的 root 设 `margin="4,4,4,4"`，把 4px 让给非客户区，
  再挂 `ncskin="skin_about_frame[_dark]"`。这个 skin 在 `values/skin.xml` 里是
  `<shape>`，内含 `<solid>` 填充、`<stroke>` 描边和 `<shadow>` 阴影——由 SOUI 渲染层
  画出，**不依赖各平台窗口管理器的 DWM 阴影**，因此跨平台一致。
  试过 `translucent="1"` + 子窗口 shape、`<ncpainter skinBorder>` 等方案，要么产生
  1×1 dummy 窗口、要么抓图全黑，最终 margin + ncskin 最稳。
  实测像素：浅色左边 `(141,146,153)`、底边 `(204,209,216)`；深色左边 `(51,51,53)`、
  底边 `(58,58,61)`。
- **确定按钮**：`skin_find_btn[_dark]`（浅蓝描边），并设 `drawFocusRect="0"` 去掉默认
  虚线焦点框。
- **正文多语言**：XML 里的标题/副标题/按钮由翻译器自动重译，但正文是 C++ 用
  `SetWindowText()` 设的，**翻译器不会碰它**。解决办法：`CAboutWnd::SetBodyBuilder()`
  存下一个 `std::wstring()` 生成器（内部对各段调 `I18n::T()`），语言切换时
  `OnDeferredLangRefresh()` → `CAboutWnd::RefreshLangIfOpen()` 重新生成正文。
  另需注意 `lang_en.xml` 里的 source 串要和 `I18n::T()` 的字面量**逐字一致**（含
  标点：一处是「，`/`。」之别导致首行翻译没命中）；换行在 XML 里写 `&#10;`，
  对应 C++ 里的 `\n`。
- **生命周期**：实例只 `new` 不 `delete`。若用 `static CAboutWnd`，进程退出时它晚于
  SOUI 全局状态析构，关闭关于框后再退进程会段错误（exit 139）。
- 自检脚本 `tools/verify_about.py`：纯 ctypes（`PrintWindow` + 手写 BMP，无 PIL），
  发 `WM_COMMAND(1601)` 打开关于框，抓亮/暗 + 中/英四种组合到 `tools/about_all_*.bmp`。

### 6.10 最大化不遮挡状态栏（手动最大化到工作区）

无边框 SOUI 窗口的客户区 == 窗口矩形。若走原生 `ShowWindow(SW_MAXIMIZE)`，
Windows 会把带 frame 补偿的窗口放到“工作区 ± frame”，底部状态栏被任务栏盖住。
照 HexEditor 的方案改为**手动最大化**：窗口矩形直接设为当前显示器的工作区
（`MonitorFromWindow` + `GetMonitorInfo` 的 `rcWork`），不进原生 zoom 态。

- `OnSysCommand` 拦截 `SC_MAXIMIZE`/`SC_RESTORE`（命令码用 `nID & 0xFFF0`，
  因为 `SCaption` 双击发的是 `SC_MAXIMIZE|HTCAPTION`），改走 `OnMaximize`/`OnRestore`；
  标题栏按钮与「视图 → 全屏」命令也调这两个函数。
- 自管 `m_bMaximized` + `m_rcRestore`（用 `WINDOWPLACEMENT.rcNormalPosition` 取还原矩形，
  避免存到被 frame 扩大的矩形）。`UpdateCaptionButtons()` 按 `m_bMaximized` 切换按钮，
  **不能**用 `IsZoomed()`（手动最大化不设 WS_MAXIMIZE 位）。
- `OnSize(SIZE_MAXIMIZED)` 投递 `WM_APP+0x36` 延迟纠正：外部 `SW_MAXIMIZE`/系统手势
  把窗口拉进原生 zoom 时，回到消息循环后 `ShowWindow(SW_RESTORE)` 再定位到工作区。
- swinx 非 Windows 平台提供 `MonitorFromWindow`/`GetMonitorInfo`/`GetWindowPlacement`，
  无需条件编译。自检脚本 `tools/verify_maximize.py`：发 `SC_MAXIMIZE` 后校验窗口矩形
  等于工作区（实测 `(0,0,1920,1020)` == 工作区，底边正好在任务栏上沿），再验还原。

### 6.11 标签页右键关闭菜单（照 HexEditor 方案）

仿 HexEditor，在任一文档标签上右键弹出「关闭 &lt;文件名&gt;」，选它关闭**被右键的那个**标签
（不是当前标签），关闭前照常走未保存询问。

- **真鼠标右键必须走 SOUI 的 `EventCtxMenu`**（`OnTabCtxMenu`，`e->pt` 是宿主客户区坐标），
  和 HexEditor 一致：SOUI 宿主窗口的 `OnMouseEvent` 消费了 `WM_RBUTTONUP`，Windows 不会
  为真鼠标右键生成 `WM_CONTEXTMENU` 到本窗口。
  **踩过的坑**：曾只绑 `WM_CONTEXTMENU`，用 `SendMessage(WM_CONTEXTMENU)` 的脚本验证 PASS，
  但真人右键弹不出菜单——脚本绕过了真实事件链，属于假阳性。
  现在 `WM_CONTEXTMENU` 仅作为兜底保留，两条路径都汇入 `ShowTabContextMenu(ptClient)`。
- 命中测试：先判 `ptClient` 是否落在 `main_tab` 矩形内，再用
  `STabCtrlEx::GetItemRectPublic()` 逐项判定。`STabCtrl::GetItemRect()` 是 protected，
  所以派生了 `src/TabCtrlEx.h` 暴露它，XML 里把 `<tabctrl>` 换成 `<tabctrl_ex>`，
  并在 `App.cpp` 注册控件类。
- 菜单用 SOUI 自绘 `SMenuEx` + 空模板 `SMENU:menu_tabclose`（`uires/smenu/menu_tabclose.xml`），
  `AppendMenu` 追加动态项；跨平台且不依赖原生 `TrackPopupMenu`，并随主题变色。
  “关闭 %s” 走 `I18n::T()`，英文为 `Close %s`。
- 验证脚本 `tools/verify_tabctx_real.py`：**真鼠标**右键非当前标签 → 检测菜单窗口出现 →
  真鼠标点菜单项 → 断言当前标签仍在、被右键文件已从标题消失。实测 PASS。

### 6.12 标签栏空白区双击新建文档

在标签头的**空白区**（最后一个标签右侧的标签条上）双击左键，执行「新建」，
和在标签上双击（切换标签）或不双击互不干扰。

- 事件用 `EVENT_ID_HANDLER(IDC_TABCTRL, EventMouseClick::EventID, OnTabMouseClick)`：
  `clickId == MOUSE_LBTN_DBCLICK` 才是双击，其它点击直接忽略。
- 命中判断：先 `GetTitleRectPublic().PtInRect(pt)` 限定在标签头（不含下方编辑器页面），
  再 `HitTestPublic(pt) < 0` 确认不在任何标签上。两个接口都在 `src/TabCtrlEx.h` 暴露
  （基类里是 protected）。
- **坐标坑**：SOUI 无 HWND 控件体系，`EventMouseClick::pt`、`GetTitleRect()`、`HitTest()`
  全用**宿主客户区坐标**。曾把 pt 减掉 tabctrl 的窗口原点 `(1,97)`，结果 y=11 落在
  标题条 y=97..123 之外，双击完全不触发；直接用 `pEvt->pt` 即正确。
- 验证脚本 `tools/verify_tabdbl.py`：真鼠标双击空白区，断言标题变成「新建 1」。实测 PASS。

### 6.13 标签栏右侧三个按钮（◀ ▶ ▾，照 HexEditor）

标签太多占满标签栏时，标签头最右侧恒显示三个 22×26 按钮：

- **◀**：标签内容整体右移（`tabPos += 120`，上限 0）——看左侧被挡住的标签。
- **▶**：标签内容整体左移（`tabPos -= 120`，下限 `GetTitleRectPublic().Width() - 内容总宽`）——看右侧被挡住的标签。
- **▾**：弹出 SOUI 自绘 `SMenuEx`（`SMENU:menu_tablist`，空根节点模板），列出所有打开文件，
  当前标签打勾；点项切到对应标签。菜单 id = 标签索引+1（0 留给“点外面取消”）。
- 布局：`tabbar_wrap` 用绝对定位（不是 hbox）；`tabctrl_ex` 用 `pos="0,0,-0,-0"` 占满整行，
  三个按钮用 `pos="-66,0" / "-44,0" / "-22,0" size="22,26"` 叠在标签头最右端 66px。
  编辑器页面仍铺满整个窗口宽度。
- `STabCtrlEx::GetTitleRect()` 从标题条右端固定扣掉 66px，用于标签命中、滚动边界和自动滚入。
  另外必须重写 `WM_PAINT`：**SOUI 基类的消息映射里登记的是 `STabCtrl::OnPaint`，单纯 override
  C++ 虚函数不会被调用**；派生类要加 `SOUI_MSG_MAP_BEGIN()/MSG_WM_PAINT_EX/SOUI_MSG_MAP_END()`，
  在基类绘制后用标签条底色覆盖右端按钮区，防止最后一个标签画到按钮下面。
- `EnsureTabVisible(nIndex)`（照 HexEditor）在新建/激活标签时按自然宽度计算目标标签左右缘，
  `tabPos` 自动调整使其完整进入可视区；连续 Ctrl+N 到标签栏满时，整体标签左移，
  最后一个标签始终停在三个按钮左边。
- 滚动边界用 `MeasureTabWidthPublic()` 逐项累加自然宽度——`GetItemRect()` 会裁剪溢出标签，
  不能用。派生类里那个函数**必须调 `BeforePaintEx(pRT)`**，否则测量出的宽度不对。
- 三个按钮的 PUA 字形在非 Windows 下替换为通用符号（◀ ▶ ☰），tip 有中英文翻译，
  皮肤随亮/暗主题切换（`skin_caption_btn[_dark]`）。
- 验证：连续 15 次 Ctrl+N 抓图确认最后一个标签自动左移、按钮清晰且无重叠；
  `tools/verify_tabscroll.py`（PrintWindow 像素比对，◀/▶ 两个方向均移动标签）、
  `tools/verify_tabbuttons.py`（三个按钮响应、▾ 菜单弹出并可切标签），
  `verify_tabctx_real.py` / `verify_tabdbl.py` 两编辑器均 PASS。
- **构建坑**：Ninja 不一定跟踪 `TabCtrlEx.h` 这类头文件的依赖；改完头文件后若 exe 时间没变，
  要删掉 `build/CMakeFiles/CodeEditor.dir/src/*.obj` 全量重编，否则验证的是旧二进制。

### 6.14 视图菜单「显示工具栏」（2026-12-04，三编辑器一致）

- HexEditor 原本已有 `IDM_VIEW_TOOLBAR=3007` / `OnActToggleToolbar()`；本轮给 CodeEditor 和
  CodeEditor2 补齐同一功能，命令 ID 统一为 `CMD_VIEW_TOOLBAR=1318`（避开语言菜单段）。
- 菜单项写在 `uires/smenu/menu_view.xml`：`check="1"`，中文「显示工具栏(&T)」，
  英文 `Show &toolbar`（`uires/lang/lang_en.xml`）。
- `OnToggleToolbar()` 照 HexEditor：`display` 属性决定隐藏时是否占位，`SetVisible()` 控制显隐；
  隐藏后标签栏 / 编辑区整体上移，不再留 38px 空带。
- `OnPopMenu()` 调 `UpdateMenuStates()`，通过 `GetMenuEx(3)->CheckMenuItem(...)` 按
  `m_pToolbar->IsVisible(TRUE)` 同步勾选态；不持久化，重启后回到默认显示。
- 验证：`tools/verify_toolbar.py` 发两次命令并用 PrintWindow 原始像素比较工具栏条带，
  CodeEditor `hidden=11.767 / restored=0.000` PASS。

### 6.15 视图菜单「显示状态栏」（2026-12-04）

- 与工具栏开关对称：`CMD_VIEW_STATUSBAR=1319`，菜单项 `check="1"`，中文「显示状态栏(&S)」，
  英文 `Show &status bar`（`uires/lang/lang_en.xml`）。
- `status_bar` XML 补 `display="0"`；`OnToggleStatusBar()` 同时切换 `display` 与 `SetVisible()`，
  所以隐藏后编辑区真正扩展到底部，不会留下 24px 空白带。
- `UpdateMenuStates()` 现在一次同步工具栏和状态栏两个勾选态，菜单弹出前由 `OnPopMenu()` 调用；
  状态不写 ini，重启后恢复默认显示。
- 验证：`tools/verify_statusbar.py` 发两次 `WM_COMMAND(1319)` 并用 PrintWindow 比较底部状态栏条带；
  CodeEditor `hidden=23.293 / restored=0.000`，底部平均 RGB 由 `[232.47, 232.47, 232.47]`
  变为 `[252.71, 252.71, 252.71]` 后完全恢复，PASS。

### 浮层滚动条（Win11 风格）

编辑器的滚动条**不用 SOUI 的布局内嵌滚动条**，改为 `CCodeEditorCtrl` 在
`SScintillaView` 绘制完之后叠加自绘（`sbWid="0"` 让 SPanel 不预留空间、不自绘）：

* 静止态 6px 圆角胶囊滑块；悬停态加宽到 14px 并画出轨道 + 两端三角箭头；
  **全程不改变布局，正文不重排**。横竖通用。
* 滑块行程要扣掉两端箭头（`SbThumbTrack()`），否则拖到顶端会盖住上箭头。
  **静止态虽然不画箭头也要同样内缩**，否则悬停时箭头一出现滑块会往下跳 14px。
* 滚动位置取自 `GetScrollBarInfo()`（`SyncScrollBars()` 把引擎状态灌进 SPanel），
  拖动通过 `ScrollToPos()`（SB_THUMBTRACK）转给引擎——`SScintillaView::OnScroll`
  对 THUMBTRACK 会把位置写进 `SIF_TRACKPOS` 再转发，THUMBPOSITION 则不会。
* 鼠标：命中滚动条时优先消费（`SetCapture` 自己处理拖动），其余原样转给基类，
  否则按下滚动条会被引擎当成开始选文本。拖动期间光标恒为箭头（否则滑到正文会变 I-beam）。
* 两个坑：① SOUI 传给控件的鼠标坐标是 **host 客户区坐标**，命中测试前要减去
  `GetClientRect().TopLeft()`；② `FillSolidRect/FillSolidRoundRect` 走 `SColor(cr)`，
  **高位字节是 alpha**，主题色是普通 RGB，混色时统一补 `0xFF`。
* 调试开关：`ED_FORCE_HOVER=1` 锁定悬停态（本机前台常被别的进程占住，真实光标进不到
  窗口，系统会立刻补发 `WM_MOUSELEAVE`），用于自动化截图验证。

### 切换标签后滚轮立即可用（2026-12-04）

- 症状：点标签切换后，焦点留在标签头，鼠标滚轮要再点一次编辑区才有反应；HexEditor
  因为所有标签共用同一个 `CHexView`，没有这个问题。
- 根因有两个：① 每个标签页有自己的 `SScintillaView`，旧页隐藏后焦点退回宿主/标签头，
  且 `STabCtrlHeaderBinder::TabSelChanged()` 会把焦点设到标签头；② 标签头按下时会取
  SOUI 鼠标捕获，`SwndContainerImpl::OnFrameMouseWheel()` 优先把滚轮发给捕获窗口而不是焦点窗口。
- 修法：`OnTabSelChanged()` 投递 `WM_APP+0x37`，`OnDeferredFocusEditor()` 在消息循环尾部
  先 `m_pTab->ReleaseCapture()`，再 `GetCurDoc()->GetEditor()->SetFocus()`。延迟一步是为了
  晚于 SOUI 事件订阅和鼠标按下/抬起的捕获处理。
- 验证：`tools/verify_tab_focus.py` 用宿主消息模拟切标签，再用 PrintWindow 比较编辑区像素；
  CodeEditor `baseline=0.684 / after tab click=0.684 / after cmd switch=0.557` PASS。

## 7. 已知限制

- **中英文切换**：走 SOUI 原生翻译器（`translator.dll` + `ITranslatorMgr`）。
  `uires/lang/lang_zh.xml` 是 identity 表，`lang_en.xml` 是 135 条英文翻译；
  两者在 `uires.idx` 的 `<lang>` 节点注册。XML 里的 `text` / `tip` / `title` 在窗口
  创建和收到 `UM_SETLANGUAGE` 时自动重译，C++ 动态文本用 `I18n::T(L"...")` 包装。
  入口在「视图 → 中文 / English」，选择写入 `CodeEditor.ini` 的 `[View] Language`。
  切换流程：`I18n::SetLanguage()` 安装新翻译器 → `SHostMgr::DispatchMessage(UM_SETLANGUAGE)`
  异步广播 → 主窗口收到 `WM_APP+0x35` 后刷新标签标题、窗口标题和状态栏。
  未命名文档的「新建 N」按当前语言动态生成，所以运行时切换也不会残留中文。
- Windows 与 Linux/macOS 的构建路径已打通；**Linux/macOS 的 GUI 行为尚未在真机逐一回归**
  （本机无 Linux 桌面环境，WSL 被安全策略拦截），CI 只验证到编译与链接。
- 非 Windows 下「在文件管理器中选中文件」退化为打开所在目录（`xdg-open`）。
- 「ANSI/GBK」编码在非 Windows 下按 UTF-8 处理（swinx 的 `GetACP()` 恒为 `CP_UTF8`），
  GBK 文件建议先转 UTF-8 再打开。
- 没有实现语法检查、自动补全（`SScintillaView` 有补全下拉框能力，可在此基础上扩展）。
- 换行后只继承上一行缩进，没有做「遇到 `{` 自动增加一级缩进」这类智能缩进。
- 「编码」菜单修改的是**保存时使用的编码**，不会重新解释已打开文件里的字节；
  要换一种方式解读文件，请用「文件 → 重新载入」。
- 查找/替换对话框是模态的（Notepad++ 是非模态），关闭后才能继续编辑。

## 8. 第三方代码声明

`src/lexers/` 下的 `.cxx` 来自 Scintilla 3.6.5（HPND 许可证，见
`soui4/third-part/Scintilla/License.txt`），仅为补齐 SOUI4 内置 Scintilla
未编译的 lexer，未做功能修改。
