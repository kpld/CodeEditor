# CodeEditor — A Cross-Platform Text Editor Based on SOUI4 + Scintilla

English | [中文](README_CN.md)

A text / code editor built with [SOUI4](https://github.com/soui4/soui) (a cross-platform C++ DirectUI framework; also mirrored on [Gitee](https://gitee.com/setoutsoft/soui4) for users in China).
The editing surface is **Scintilla** — hosted in SOUI through its `SScintillaView` control — and syntax highlighting is done by Scintilla's own lexers, so the editor gets the same highlighting engine as Notepad++ / SciTE while the surrounding UI (tabs, menus, dialogs, themes) is pure SOUI and shared across Windows / Linux / macOS through SOUI's `swinx` adaptation layer.

![CodeEditor main window — dark theme](screenshots/main-dark.png)

## 1. Features

| Area | Capabilities |
| --- | --- |
| Tabs | Multi-tab editing, tab list / close menus, per-tab document state |
| Editing | Undo / redo, duplicate / delete / move current line, toggle line & block comments, upper / lower case conversion, indent / unindent, trim trailing whitespace |
| Search | Find & replace dialog |
| Encoding | UTF-8, UTF-8 with BOM, ANSI (local code page), UTF-16 LE / BE; line-ending conversion between CRLF (Windows) and LF (Unix) |
| Highlighting | 52 built-in Scintilla lexers (C/C++, C#, Python, Rust, Lua, JavaScript, SQL, JSON, Markdown, Bash, PowerShell, Verilog / VHDL, and more), selected from the Language menu |
| Theming | Light / dark themes |
| Languages | Chinese / English UI |

## 2. Screenshots

Code folding (light theme):

![Code folding — light theme](screenshots/folding.png)

Find dialog and Go to Line dialog:

![Find dialog](screenshots/find.png)

![Go to Line dialog](screenshots/goto-line.png)

## 3. Building

The editor links SOUI4 and the Scintilla library that ships inside SOUI4's `third-part/Scintilla`; the lexer sources under `src/lexers/` are compiled into the app.

```bash
# 1) Get SOUI4 into soui4/ (if it does not exist yet)
git clone https://github.com/soui4/soui.git soui4
# In China, use the Gitee mirror instead (same code base):
# git clone https://gitee.com/setoutsoft/soui4.git soui4

# 2) Initialise the swinx submodule inside SOUI4 (needed on Linux / macOS)
git -C soui4 submodule update --init
```

### Windows (VS 2022)

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target CodeEditor
```

### Linux / macOS

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target CodeEditor -j$(nproc)
```

The executable and the SOUI runtime libraries are written to `build/bin/`; the app's own resources live in `uires/` and are synced there automatically at build time.

## 4. License

This project is released under the [MIT License](LICENSE).

Third-party components keep their own licenses:

- [SOUI4](https://github.com/soui4/soui) — see the SOUI4 repository.
- [Scintilla](https://www.scintilla.org/) — the lexer sources under `src/lexers/` are from Scintilla; see `src/lexers/LICENSE-Scintilla.txt`. The Scintilla library itself comes from SOUI4's `third-part/Scintilla`.
