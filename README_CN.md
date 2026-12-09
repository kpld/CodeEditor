# CodeEditor — 基于 SOUI4 + Scintilla 的跨平台文本编辑器

[English](README.md) | 中文

一个用 [SOUI4](https://gitee.com/setoutsoft/soui4)（跨平台 C++ DirectUI 框架，GitHub 镜像：[soui4/soui](https://github.com/soui4/soui)）写的文本 / 代码编辑器。
编辑区控件是 **Scintilla**——通过 SOUI 的 `SScintillaView` 控件承载；语法高亮同样用 Scintilla 自带的 lexer 完成，等于拥有与 Notepad++ / SciTE 相同的着色引擎，而标签栏、菜单、对话框、主题等外围 UI 全部由 SOUI 实现，经 `swinx` 适配层共享于 Windows / Linux / macOS。

![CodeEditor 主窗口——深色主题](screenshots/main-dark.png)

## 1. 功能

| 方面 | 能力 |
| --- | --- |
| 标签页 | 多标签编辑、标签列表 / 关闭菜单、每标签独立文档状态 |
| 编辑 | 撤销 / 恢复、复制当前行、删除当前行、当前行上移 / 下移、切换行注释、块注释 / 取消块注释、大小写转换、增减缩进、清理行尾空格 |
| 查找 | 查找与替换对话框 |
| 编码 | UTF-8、UTF-8 with BOM、ANSI（本地代码页）、UTF-16 LE / BE；换行符 CRLF（Windows）与 LF（Unix）互转 |
| 高亮 | 内置 52 个 Scintilla lexer（C/C++、C#、Python、Rust、Lua、JavaScript、SQL、JSON、Markdown、Bash、PowerShell、Verilog / VHDL 等），从「语言」菜单切换 |
| 主题 | 浅色 / 深色主题 |
| 界面语言 | 中文 / 英文 |

## 2. 截图

代码折叠（浅色主题）：

![代码折叠——浅色主题](screenshots/folding.png)

查找对话框与转到行对话框：

![查找对话框](screenshots/find.png)

![转到行对话框](screenshots/goto-line.png)

## 3. 构建

本工程链接 SOUI4 以及 SOUI4 `third-part/Scintilla` 中自带的 Scintilla 库；`src/lexers/` 下的 lexer 源码直接编进主程序。

```bash
# 1) 把 SOUI4 克隆到 soui4/（若尚不存在）
git clone https://gitee.com/setoutsoft/soui4.git soui4
# 海外可用 GitHub 源（同一代码库）：
# git clone https://github.com/soui4/soui.git soui4

# 2) 初始化 SOUI4 里的 swinx 子模块（Linux / macOS 需要）
git -C soui4 submodule update --init
```

### Windows（VS 2022）

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target CodeEditor
```

### Linux / macOS

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target CodeEditor -j$(nproc)
```

可执行文件与 SOUI 运行时库输出到 `build/bin/`；应用资源在 `uires/`，构建时自动同步过去。

## 4. 许可

本项目以 [MIT 许可证](LICENSE) 发布。

第三方组件保留各自的许可证：

- [SOUI4](https://gitee.com/setoutsoft/soui4)——见 SOUI4 仓库。
- [Scintilla](https://www.scintilla.org/)——`src/lexers/` 下的 lexer 源码来自 Scintilla，许可证见 `src/lexers/LICENSE-Scintilla.txt`；Scintilla 库本体来自 SOUI4 的 `third-part/Scintilla`。
