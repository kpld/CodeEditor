# CodeEditor — A Cross-Platform Code Editor Built on SOUI4 + Scintilla

English | [中文](README_CN.md)

A cross-platform code editor (Windows / Linux / macOS) built with the **SOUI4** UI framework and the
**Scintilla** editing engine, with a Notepad++-style layout (menu bar / toolbar / tabbed documents / status bar).

![CodeEditor main window — dark theme](screenshots/main-dark.png)

Window layout:

```
┌──────────────────────────────────────────────────────────────┐
│ CodeEditor — main.cpp - CodeEditor            ─  □  ×        │ Title bar
├──────────────────────────────────────────────────────────────┤
│ File(F) Edit(E) Search(S) View(V) Language(L) Encoding(N)    │ Menu bar
├──────────────────────────────────────────────────────────────┤
│ [New][Open][Save] │ [Undo][Redo] │ [Cut][Copy][Paste] │ ...  │ Toolbar
├──────────────────────────────────────────────────────────────┤
│ ┌ main.cpp ×┐ ┌ lang.h ┐ ┌ notes.md ┐                        │ Tabs
│ │  1  #include <stdio.h>                                     │
│ │  2  int main()                                             │ Editing area
│ │  3  {                                                     │
├──────────────────────────────────────────────────────────────┤
│ Ln 3, Col 5  Sel 0  Length 128      UTF-8  CRLF  C/C++  INS  100% │ Status bar
└──────────────────────────────────────────────────────────────┘
```

## Screenshots

Code folding (light theme):

![Code folding — light theme](screenshots/folding.png)

Find dialog and Go to Line dialog:

![Find dialog](screenshots/find.png)

![Go to Line dialog](screenshots/goto-line.png)

## 1. Features

**Files**: New / Open / Reload / Save / Save As / Save All / Close / Close All / Close Others /
Open Containing Folder. The session is saved on exit and the previously open files are restored
on the next start. Drag one or more files from Explorer onto the window to open them
(an already-open file just switches to its tab; folders are ignored). Drag & drop is implemented
on both Windows and the swinx non-Windows backends, with no conditional compilation.

**Editing**: Undo / Redo / Cut / Copy / Paste / Select All; duplicate current line, delete current
line, move current line up / down; toggle line comment and block comment; upper / lower case
conversion; indent / unindent; trim trailing whitespace.

**Search**: Find / Replace with case sensitivity, whole-word match, regular expressions and
wrap-around search; Find Next / Previous; Go to Line; Mark All matches.

**View**: line numbers, toolbar, status bar, folding margin, word wrap, visible whitespace,
indent guides, highlight current line; zoom in / out / reset; light / dark themes that switch the
whole window (title bar, menu bar, toolbar, tab bar, status bar and editing area together);
maximize / restore. Maximize is done manually against the monitor work area (see §5.10),
so the status bar is never covered by the taskbar.

**Code folding**: the folding margin next to the line numbers shows hollow +/− boxes per syntax
level; click a box to fold / unfold that block. The View menu offers Fold Current / Fold All /
Unfold All. Fold levels are computed by the lexer while colourising; C/C++ additionally folds
comment blocks, preprocessor directives and `} else {`.

**Encodings**: read / write UTF-8 (with or without BOM), ANSI (local code page), UTF-16 LE / BE;
line endings can be converted between CRLF / LF / CR.

**Syntax highlighting** — 71 languages plus plain text, all through Scintilla lexers:

| Group | Languages |
| --- | --- |
| Common | C/C++, C#, Java, JavaScript, TypeScript, Go, Rust, Zig, Swift, Kotlin, Scala, Dart, Python, Ruby, PHP, Perl, Lua, R, MATLAB |
| System / scripting | Shell (Bash), Batch, PowerShell, Visual Basic, Tcl/Tk, Erlang, Haskell, Lisp/Scheme, OCaml, Nim, D, Ada, Fortran, COBOL, Pascal/Delphi, Assembly, AutoIt, Crontab |
| Web / markup | HTML, XML, SVG, CSS, JSON, YAML, Markdown, CoffeeScript, LaTeX/TeX, Vue SFC |
| Data / config | SQL, INI, TOML, Protocol Buffers, Diff/Patch, Makefile, CMake, NSIS, Inno Setup |
| Hardware / firmware | Verilog, VHDL, Intel HEX, Motorola S-record |
| Documents / dialects / other | BibTeX, TeX, T-SQL, MySQL dialect, PostScript, POV-Ray |
| Data / config (extra) | Apache/Nginx config, Windows Registry, gettext PO, compiler error lists, ASN.1 |

Go / Swift / Kotlin / Scala / Dart / Protocol Buffers reuse the `cpp` lexer, TOML reuses `props`
and SVG reuses `xml` (each with its own keyword table); everything else has a dedicated lexer.
JSON uses the official standalone LexJSON. Intel HEX and Motorola S-record share `LexHex.cxx`
(one file containing 3 LexerModules). All lexer sources come from the **Scintilla 3.6.5 official
release** (byte-identical `SciLexer.h` with the version bundled in SOUI4); see
`src/lexers/README.md`. The language menu `uires/smenu/menu_language.xml` is generated from the
LangDef table by `tools/gen_langdef2.py` (that script is not published with this repo).

**Notes on Zig / Vue / Dart** (no Scintilla upgrade; existing lexers are reused): Zig and Dart
use the `cpp` lexer with their own keyword tables. Vue SFC uses the `hypertext` lexer with a
dedicated generated `s_vueStyles` table (111 style constants covering the embedded-JavaScript
`SCE_HJ_*` styles, which the plain `s_htmlStyles` table's 26 `SCE_H_*` entries do not include),
so JavaScript inside `<script>` is coloured properly. However, `{{ }}` interpolation and
directives such as `v-if` are treated as ordinary attributes, and `<style>` blocks get no
dedicated CSS colouring — inherent limits of the lexer-reuse approach; finer highlighting would
need a container-mode custom styler or tree-sitter.

The language is auto-detected from the file extension (and from special file names such as
`Makefile` / `CMakeLists.txt`) and can be switched manually from the Language menu.
**The Language menu is grouped into submenus** as in the table above — 72 flat entries would
overflow the screen, and SOUI menus do not wrap into columns automatically.

## 2. Directory Structure

```
CodeEditor/
├─ CMakeLists.txt              Top-level build script (pulls soui4 in as a source dependency)
├─ build.bat                   One-click Windows build script
├─ src/
│  ├─ App.cpp                  Entry point: SApplication / SAppCfg setup
│  ├─ MainWnd.h/.cpp           Main window: layout init, documents & tabs, config & session
│  ├─ MainWnd_Cmd.cpp          Command dispatch (menus / toolbar / shortcuts share one entry)
│  ├─ CodeEditorCtrl.h/.cpp    ★ Editor control: derives from SScintillaView; language & colours
│  ├─ LangDef.h/.cpp           ★ 72 language definitions (71 highlighted): ext → lexer + keywords + styles
│  ├─ Theme.h/.cpp             Light / dark palettes (colours picked by "semantic role")
│  ├─ Document.h/.cpp          Document model: path / encoding / line endings / modified state
│  ├─ EncodingUtil.h/.cpp      BOM detection, UTF-8/ANSI/UTF-16 conversion, line-ending handling
│  ├─ FindReplaceDlg.h/.cpp    Find / Replace dialog
│  ├─ InputDlg.h/.cpp          Generic input dialog (used by Go to Line)
│  ├─ LexerReg.h/.cpp          ★ Registers the extra lexers into Scintilla's catalogue
│  ├─ AboutWnd.h               ★ Self-drawn About window on all platforms (follows app theme)
│  ├─ TabCtrlEx.h              Tab-control subclass exposing the protected hit-test APIs
│  ├─ I18n.h/.cpp              Chinese/English translator wiring (language switch, ini config)
│  ├─ CodeEditor.rc / app.ico  Windows resource script and exe icon
│  ├─ ids.h                    Control IDs / command IDs (mirror the ids in uires)
│  └─ lexers/                  Lexer sources imported from Scintilla 3.6.5 (see its README)
├─ uires/                      SOUI resources (plain text only, no binary images)
│  ├─ uires.idx                Resource index
│  ├─ layout/                  Main window + two dialogs + About window layouts
│  ├─ smenu/                   9 menu files (7 menu-bar menus + tab context / list menus)
│  ├─ values/                  Colours / skins / strings
│  ├─ lang/                    Chinese/English language tables (lang_zh.xml / lang_en.xml)
│  ├─ svg/                     Toolbar icons (SVG, rasterised at runtime by nanosvg)
│  ├─ image/ / uidef/          Further resources and UI definitions
├─ tools/                      Self-check scripts (verify_*.py, pixel-level PrintWindow checks)
├─ .github/workflows/          Three manually triggered CI workflows (see §3)
└─ soui4/                      SOUI4 source tree (fetched at build time, not in this repo, see §3)
   └─ swinx/                   SOUI4's cross-platform adaptation layer (submodule)
```

## 3. Dependencies and Building

| Dependency | Notes |
| --- | --- |
| SOUI4 | Placed in `soui4/` (including `swinx/`). If missing, see "Getting SOUI4" below |
| Scintilla | Bundled with SOUI4 in `third-part/Scintilla` (LexCPP / LexHTML built in) |
| Compiler | Windows: VS 2019/2022 + Windows SDK; Linux/macOS: GCC/Clang + CMake ≥ 3.16, Ninja |

### Getting SOUI4

```bash
git clone https://github.com/soui4/soui.git soui4
cd soui4
# The current official soui4 gitlink points at a swinx commit that was deleted by a history
# rewrite, so do NOT run a plain submodule update; fetch the official swinx master manually:
rm -rf swinx
git init swinx
git -C swinx remote add origin https://github.com/soui4/swinx.git
git -C swinx fetch --depth 1 origin master
git -C swinx checkout FETCH_HEAD
```

The local `soui4/` tree is pinned at soui4 `438cea2` (2026-11-19) + swinx `23e62b1` (2026-11-19).
Current official SOUI4 has absorbed all the local patches HexEditor used to carry (SPanel scroll
throttling, shostwnd maximize, menu tabs, Skia underlines, GDI font conversion, swinx MIIM_FTYPE),
so CodeEditor no longer needs a `patches/` directory.

### Windows

```bat
build.bat            :: Release by default
build.bat Debug
```

`build.bat` builds with the **Ninja** generator and a manually constructed MSVC environment
(INCLUDE/LIB/PATH), without relying on CMake's registry probing — so it still works when VS is
installed at a non-default path (this machine: `C:\VS2022`) or when `reg.exe` is blocked by
security policy.

> The `VSDIR / VCVER / SDKVER` values at the top of the script match this machine
> (`C:\VS2022`, MSVC `14.44.35207`, Windows SDK `10.0.26100.0`); adjust them per the comments
> on other machines.

Output: `build\bin\CodeEditor.exe` (Ninja is a single-config generator, so Debug/Release share
the path), alongside `soui4.dll`, `render-skia.dll`, `imgdecoder-stb.dll`,
`soui-sys-resource.dll` and `uires\`.

Manual build (from a shell with the MSVC environment already set up):

```bat
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target CodeEditor -j 8
```

> SOUI4's demos / games / tools are switched off in the top-level `CMakeLists.txt`
> (`SOUI_BUILD_DEMOS=OFF` etc.), so only the framework itself is compiled — this saves a lot
> of build time.

### Linux (Debian / Ubuntu)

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

ARM64 additionally needs `-DPNG_HARDWARE_OPTIMIZATIONS=OFF`. The Linux backend is X11/XCB
(Wayland sessions need XWayland). System resources ship as `soui-sys-resource.zip` and are
copied into `build/bin/` automatically after the build.

### macOS

```bash
brew install cmake ninja pkgconf glfw glew
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DPNG_HARDWARE_OPTIMIZATIONS=OFF
cmake --build build --target CodeEditor -j$(sysctl -n hw.ncpu)
```

### CI

`.github/workflows/` contains three manually triggered workflows (Windows x86_64,
Linux x86_64, Linux arm64). Each fetches the latest official soui4 + swinx from upstream
before building — they do not rely on a vendored `soui4/` copy in this repo.

### Cross-platform adaptation points

| Place | Approach |
| --- | --- |
| `CMakeLists.txt` | `project(... LANGUAGES C CXX)`; `WIN32` option and `.rc` switched per platform; non-Windows adds `swinx/include`; no hard-coded `WCHAR_SIZE=2` |
| `App.cpp` | Non-Windows provides `main()` with hand-written UTF-8→UTF-32 argv conversion; system resources come from a DLL on Windows and a zip elsewhere; both `\` and `/` path separators accepted |
| `EncodingUtil.cpp` | Windows keeps using the system wide-char APIs; on POSIX `wchar_t` is UTF-32, so UTF-8↔UTF-32 is hand-written and UTF-16 surrogate pairs are encoded/decoded explicitly |
| `MainWnd_Cmd.cpp` | `explorer.exe /select,` becomes `xdg-open` for Open Containing Folder; the About box is the self-drawn `AboutWnd.h` on all platforms (SVG icon), with its body text kept as a generator so it can be rebuilt after a language switch |
| `LexCaml.cxx` | swinx has no `IsDBCSLeadByteEx`; lead bytes are judged by the Shift-JIS/GBK/EUC-KR/Big5 first-byte ranges directly |
| `MainWnd.cpp` | Segoe MDL2 Assets has no glyphs on Linux; replaced by generic Unicode symbols at startup |
| `uires/` | Added `about.xml` + `XML_ABOUT` resource entry + dialog button skins |

## 4. Keyboard Shortcuts

| Shortcut | Action | Shortcut | Action |
| --- | --- | --- | --- |
| Ctrl+N | New | Ctrl+S | Save |
| Ctrl+O | Open | Ctrl+Shift+S | Save As |
| Ctrl+W | Close current tab | Ctrl+Tab / Ctrl+Shift+Tab | Next / previous tab |
| Ctrl+F | Find | Ctrl+H | Replace |
| Ctrl+G | Go to Line | F3 / Shift+F3 | Find next / previous |
| Ctrl+D | Duplicate current line | Ctrl+L | Delete current line |
| Ctrl+Q | Toggle line comment | Ctrl+` | Reset zoom |

The remaining editing shortcuts (Ctrl+Z/Y/X/C/V/A, Ctrl+mouse-wheel zoom) are handled natively
by the Scintilla engine.

## 5. Implementation Notes

### 5.1 Why `SScintillaView` instead of `ScintillaWnd`

SOUI4's `controls.extend` offers two ways to embed Scintilla:

- `ScintillaWnd`: wraps Scintilla as a real HWND child window;
- `SScintillaView`: a **windowless (headless)** Scintilla engine that draws directly onto SOUI's
  render target, with mouse / keyboard / IME / scrollbar events forwarded by the control.

The windowless variant fits a multi-tab editor better: every tab page is an ordinary `SWindow`,
so there are no native-child-window z-order, clipping or focus problems, and HWNDs do not pile
up as tabs are opened.

`CCodeEditorCtrl` derives from `SScintillaView` and does only three things:

1. configures language and styles via `SendEditor(SCI_*)`;
2. handles `SCN_*` notifications (caret position, line-count changes, modified state);
3. adds editor-level operations: find & replace, line editing, shortcuts.

### 5.2 Languages and colours: style number → semantic role

Each lexer's style numbers (`SCE_*`) mean something different, but all of them can be mapped
onto a small set of **semantic roles** (default text / comment / keyword / number / string /
operator / preprocessor / tag / attribute …).

- `LangDef.cpp` gives each language a table of `(style number, role, bold, italic)`;
- `Theme.cpp` maps `role → colour` for the light and dark palettes;
- switching language or theme is then just a re-walk of the style table — no per-language
  colour code.

### 5.3 Where the other 59 lexer modules came from

The Scintilla bundled with SOUI4 compiles only `LexCPP` and `LexHTML` (the C family and
HTML/XML/PHP). The remaining lexers were imported from the **Scintilla 3.6.5 official sources**
(the same version as the bundled one) into `src/lexers/` — 52 `.cxx` files, 59 LexerModules in
total — and are registered in `LexerReg.cpp` through `Catalogue::AddLexerModule()`:

```cpp
extern LexerModule lmPython;
Catalogue::AddLexerModule(&lmPython);
```

Registration happens in `WinMain`, before any editor control is created; afterwards
`SCI_SETLEXERLANGUAGE("python")` just works. SOUI4's third-party code is untouched and
Scintilla does not need to be rebuilt.

**Adding a language** takes three steps: drop the lexer's `.cxx` into `src/lexers/`, register
it in `LexerReg.cpp`, and add one row to the `LangDef.cpp` table (plus the matching item in
`uires/smenu/menu_language.xml`).

### 5.4 Encodings and line endings

The editor works in **UTF-8** internally:

- Opening: the encoding is detected from the BOM (UTF-8 / UTF-16); without a BOM the content
  is validated as UTF-8 and decoded as the local code page (GBK) if validation fails;
- Saving: UTF-8 is converted back to the document's recorded encoding; BOMs are written
  automatically for UTF-8-BOM / UTF-16;
- Line endings are counted and recorded at load; new lines use the recorded ending, and the
  Encoding menu converts the whole document (`SCI_CONVERTEOLS`, undo stack preserved).

### 5.5 UI resources

Everything in `uires` is plain text — no binary images at all:

- The toolbar icons are a single `240x20` SVG holding 12 icons of `20x20` (stroke width raised
  to 2 for clarity), sliced with `<imglist src="svg:tb_icons" states="12"/>`; the buttons use
  the flat `skin_tb_btn` skin (no background until hover).
- **The title-bar app icon is an SVG** (`svg/app_icon.svg` + `skin_app_icon` + `<img>`), not
  `<icon>`: `<icon>` is HICON + `DrawIconEx` internally and draws nothing on a **Skia render
  target** (HexEditor gets away with it because it renders through GDI). The taskbar / Alt-Tab
  icon still comes from the ico via `<SOUI smallIcon="ICON_APP:16">`.
- **The exe file icon** (what Explorer shows) comes from the embedded `src/CodeEditor.rc`:
  ```rc
  #define IDI_APPICON 101        // the #define must not be omitted, see below
  IDI_APPICON ICON "app.ico"
  ```
  The `#define` is load-bearing. rc.exe does not error on an undefined identifier — it treats
  it as a **string resource name**, so the `RT_GROUP_ICON` group gets a string id instead of a
  numeric one, and **Explorer only honours the icon group with the smallest numeric id**: the
  string-named group is ignored and Explorer keeps showing the old icon. After changing the
  ico you also have to `touch src/CodeEditor.rc` (the build system does not track .ico files
  referenced from .rc as dependencies) and refresh the icon cache: `ie4uinit.exe -show`.
- Tab pages use `focusable="0"` to drop the keyboard-focus dotted rectangle;
- window buttons, scrollbars, tabs and checkboxes use the skins from `soui-sys-resource`;
- colours, fonts and spacing all live in XML — restyling needs no recompilation.

### 5.6 Layout pitfalls (three easy ways to get an empty window)

If these are wrong, the UI "looks fine but is completely empty", which is easily mistaken for
a rendering bug:

1. **The main window's outermost vbox must be `size="-2,-2"`.** SOUI's linear layout only
   distributes remaining space by `weight` when the container's own size is **not**
   wrap-content (`-1`) — see the `size != SIZE_WRAP_CONTENT` check in `SLinearLayout.cpp`.
   Without an explicit size on the outermost `<window layout="vbox">`, its height wraps its
   content, the `weight="1"` tab control gets no height, the status bar is pushed right under
   the toolbar and the editing area disappears entirely.
2. **Each tab `<page>` must be `layout="vbox"`, and the editor `size="-2,0" weight="1"`.**
   `STabCtrl::InsertItem` only guarantees the page itself is match-parent; without a layout
   manager inside the page, a size-less `<codeeditor>` is placed at `0x0` — the text *is* in
   the Scintilla engine (the status bar shows its length) but the control never paints.
3. **Dialogs must be stretched explicitly, too.** A dialog's `<root><window layout="vbox">`
   also needs `size="-2,-2"`, and the content `<window layout="vbox" weight="1">` needs
   `size="-2,0"`. Otherwise the content shrinks to wrap width: `<edit>` controls collapse to
   0 width (no visible input box) and the button row's `weight` spacers stop working (buttons
   no longer right-align). This bites hardest on small dialogs with little content.

### 5.7 How folding is implemented

Scintilla folding is two-stage — "the lexer computes levels + the engine draws markers from
the levels" — no manual indent analysis is needed:

1. `SCI_SETPROPERTY("fold", "1")` enables lexer folding. It **must be set before
   `SCI_COLOURISE`**, because fold levels are written into each line during colourising.
   C/C++ also enables `fold.comment` / `fold.preprocessor` / `fold.at.else`.
2. The folding margin is margin 2 (margin 0 stays empty, margin 1 is line numbers);
   `SCI_SETMARGINMASKN(2, SC_MASK_FOLDERS)` restricts it to fold markers and
   `SCI_SETMARGINSENSITIVEN(2, TRUE)` makes it clickable.
3. The seven `SC_MARKNUM_FOLDER*` marker types are defined with `SCI_MARKERDEFINE`; their
   positions are decided by the engine from the fold levels — **no `SCI_MARKERADD` needed**.
4. Clicks: in `SCN_MARGINCLICK`, check `scn.margin == 2` and call
   `SCI_TOGGLEFOLD(SCI_LINEFROMPOSITION(scn.position))`.

Lessons learned the hard way:

- **Do not include `SC_AUTOMATICFOLD_CLICK` in `SCI_SETAUTOMATICFOLD`.** With it, the engine
  toggles the fold itself *and* the hand-written toggle in `SCN_MARGINCLICK` fires too — one
  click folds twice and looks like nothing happened. Only `SHOW | CHANGE` are used here;
  clicks are handled manually.
- **Fold markers must contrast with the margin background.** The first attempt used the
  line-number text colour `#808080` as fill on the `#F0F0F0` margin background; at 8 px the
  boxes were nearly invisible and folding "looked broken" (it was confirmed to be drawing
  only by temporarily switching the markers to pure red).
- **Box markers colour differently from arrows** (see `DrawBox` in `src/LineMarker.cxx`):
  for `SC_MARK_BOXPLUS` / `BOXMINUS`, `fore` is the **box fill** and `back` is both the
  **1 px outline** and the **+/− symbol**; `SC_MARK_VLINE` / `LCORNER` / `TCORNER` draw
  their lines with `back`. Setting fore == back like the arrow markers turns the box into a
  solid blob.
- **Making the boxes "hollow"**: Scintilla marker colours have no alpha channel, so true
  transparency is impossible. Instead the fill `fore` is set to the margin background colour
  (`th.crMarginBack`) and the outline/symbol `back` to dark grey `#606060` (`#A8A8A8` in the
  dark theme), with the connector lines in the same grey — visually a hollow box with a dark
  +/− on the margin background.
- The folding margin width is derived from `SCI_TEXTHEIGHT` (`line height × 0.85`, minimum
  12 px) and must be refreshed in `ZoomIn/ZoomOut/ZoomReset`.

### 5.8 Light / dark themes across the whole window

Theming has two layers:

- **Inside the editor** (background, syntax colours, line-number margin, current line,
  selection, fold markers) is driven by `STheme` and pushed into Scintilla by
  `CCodeEditorCtrl::ApplyTheme()`.
- **The window chrome** (title bar, menu bar, toolbar, tab bar, status bar) is driven by
  `STheme::chrome` and refreshed by `CMainWnd::ApplyChromeTheme()` at startup and on every
  theme switch.

Chrome-refresh details:

- A plain `<window>`'s background is filled by `SWindow::OnEraseBkgnd` from `colorBkgnd`, so
  a runtime `SetAttribute(L"colorBkgnd", L"#RRGGBB")` recolours it immediately (`ATTR_COLOR`
  repaints by itself). Note that `SWindow::OnPaint` does *not* fill the background — an
  earlier "colorBkgnd doesn't work" conclusion was actually a test case with height 0.
- Menu item text colour is hard-coded in `<btnstyle colorText>` and is not inherited from the
  menubar, so the menubar's children are walked and set one by one. `SMenuBar::GetMenuItem()`
  is protected; a generic `GetWindow(GSW_FIRSTCHILD)` / `GetWindow(GSW_NEXTSIBLING)` walk
  does the job.
- **Toolbar icons / title-bar window buttons / tabs** are skins and need light variants in
  the dark theme, switched with `SetAttribute(L"iconSkin"/L"skin"/L"tabSkin", L"...")`
  (all `ATTR_SKIN(..., TRUE)`):
  - `svg/tb_icons_dark.svg`: toolbar icons, stroke `#3C3C3C` → `#D4D4D4`;
  - `svg/btn_{min,max,restore,close}_dark.svg`: window buttons, 3 states
    (normal/hover/push), the close button's hover/push get a red background
    (`#E81123` / `#C50F1F`);
  - `skin_tab_dark` / `skin_tabpage_dark`: `colorrect` skins; the selected state goes through
    `PushDown` (`STabCtrl::OnPaint` sets `dwState = WndState_PushDown` for the current page).

Not covered yet: drop-down menu popups, scrollbars and the dialogs (`dlg_find` / `dlg_input`)
still use the system light skins from `soui-sys-resource.dll`. SOUI does ship a
`soui-sys-resource-dark` resource tree, but swapping the whole system skin set means reloading
the system resource package and rebuilding the windows — a separate project.

> **Menu skins are rebuilt only once, at startup; switching the theme at runtime does not
> touch the menus.** Reason: `SMenuBar::PopMenu()` keeps `m_pHostMenu->m_pNowMenu` as its
> "a menu is currently open" state; destroying/rebuilding the SMenuEx window mid-session
> (`DestroyMenu()+LoadMenu2()`) corrupts that state — afterwards every click returns early at
> `if (m_pNowMenu != NULL) return 0;` and **menus never open again until restart**. So
> `RebuildMenuSkins()` is called only in `OnInitDialog`, while no menu window has been shown
> yet. Cost: after a runtime theme switch, drop-down menu colours follow only on the next
> start; title bar / menu bar / toolbar / tab bar / status bar / editing area all switch
> immediately.

### 5.9 The About window: self-drawn on all platforms, with border shadow and localisation

All platforms use the same SOUI-drawn `CAboutWnd` (`src/AboutWnd.h`) instead of per-platform
implementations. The Windows-native `MessageBoxIndirectW` only follows the *system* dark mode,
not the editor's own theme, and swinx on Linux/macOS has no `MessageBoxIndirect` at all. One
self-drawn window keeps theme, localisation and appearance identical everywhere.

- **Border and shadow**: `about.xml`'s root sets `margin="4,4,4,4"`, reserving 4 px for the
  non-client area, and attaches `ncskin="skin_about_frame[_dark]"`. That skin in
  `values/skin.xml` is a `<shape>` with `<solid>` fill, `<stroke>` outline and `<shadow>` —
  drawn by SOUI's render layer, **not** by the platform window manager's DWM shadow, so it
  looks the same on every platform. (`translucent="1"` + child-window shapes and
  `<ncpainter skinBorder>` were tried first; they produced 1×1 dummy windows or all-black
  captures. margin + ncskin proved the stable route.) Measured pixels: light theme left edge
  `(141,146,153)`, bottom edge `(204,209,216)`; dark theme `(51,51,53)` / `(58,58,61)`.
- **OK button**: `skin_find_btn[_dark]` (light-blue outline) with `drawFocusRect="0"` to drop
  the default dotted focus rectangle.
- **Localised body text**: titles/subtitles/buttons in XML are re-translated by the translator
  automatically, but the body is set from C++ via `SetWindowText()`, which the translator
  never touches. `CAboutWnd::SetBodyBuilder()` therefore stores a `std::wstring()` generator
  (each paragraph passed through `I18n::T()`); on a language switch,
  `OnDeferredLangRefresh()` → `CAboutWnd::RefreshLangIfOpen()` regenerates the body. The
  `source` strings in `lang_en.xml` must match the `I18n::T()` literals **character for
  character** (one entry missed because of a "，/。" punctuation difference); line breaks are
  `&#10;` in XML and `\n` in C++.
- **Lifetime**: the instance is `new`-ed and never `delete`-d. A `static CAboutWnd` is
  destroyed after SOUI's global state at process exit; closing the About box and then exiting
  segfaulted (exit 139).
- Self-check: `tools/verify_about.py` — pure ctypes (`PrintWindow` + hand-written BMP, no
  PIL); sends `WM_COMMAND(1601)` to open the About box and captures all four light/dark ×
  Chinese/English combinations to `tools/about_all_*.bmp`.

### 5.10 Maximize without covering the status bar (manual maximize to the work area)

For a borderless SOUI window, client area == window rectangle. A native
`ShowWindow(SW_MAXIMIZE)` places the frame-compensated window over "work area ± frame" and
the taskbar covers the bottom status bar. Following HexEditor, maximize is done **manually**:
the window rectangle is set to the current monitor's work area (`MonitorFromWindow` +
`GetMonitorInfo`'s `rcWork`) without entering the native zoomed state.

- `OnSysCommand` intercepts `SC_MAXIMIZE`/`SC_RESTORE` (command codes masked with `0xFFF0`,
  because `SCaption` double-clicks send `SC_MAXIMIZE|HTCAPTION`) and routes them to
  `OnMaximize`/`OnRestore`; the title-bar buttons and the View → Full Screen command call
  the same two functions.
- State is kept manually in `m_bMaximized` + `m_rcRestore` (the restore rectangle from
  `WINDOWPLACEMENT.rcNormalPosition`, avoiding a frame-inflated rectangle).
  `UpdateCaptionButtons()` follows `m_bMaximized` — **not** `IsZoomed()`, since manual
  maximize does not set the WS_MAXIMIZE bit.
- `OnSize(SIZE_MAXIMIZED)` posts a deferred `WM_APP+0x36` correction: if an external
  `SW_MAXIMIZE` or a system gesture does push the window into the native zoomed state, the
  message loop restores it and repositions it onto the work area.
- swinx provides `MonitorFromWindow`/`GetMonitorInfo`/`GetWindowPlacement` on non-Windows
  platforms, so no conditional compilation is needed. Self-check: `tools/verify_maximize.py`
  sends `SC_MAXIMIZE` and asserts the window rectangle equals the work area (measured
  `(0,0,1920,1020)` == work area, bottom edge exactly at the taskbar's top), then verifies
  restore.

### 5.11 Tab-strip details

**Right-click close menu** (following HexEditor): right-clicking any document tab pops up
"Close \<file name\>" and closes *the clicked* tab (not the current one), with the usual
unsaved-changes prompt.

- A real mouse right-click must go through SOUI's `EventCtxMenu` (`OnTabCtxMenu`; `e->pt` is
  in host client coordinates): the SOUI host window consumes `WM_RBUTTONUP`, so Windows never
  generates a `WM_CONTEXTMENU` for a real right-click in this window. **Pitfall**: an earlier
  version bound only `WM_CONTEXTMENU` and "passed" a scripted `SendMessage(WM_CONTEXTMENU)`
  check, but a real right-click never opened the menu — the script bypassed the real event
  chain (a false positive). `WM_CONTEXTMENU` is now kept only as a fallback; both paths
  converge on `ShowTabContextMenu(ptClient)`.
- Hit testing: first check `ptClient` is inside the `main_tab` rectangle, then per-item with
  `STabCtrlEx::GetItemRectPublic()`. `STabCtrl::GetItemRect()` is protected, hence the
  `src/TabCtrlEx.h` subclass; the XML uses `<tabctrl_ex>` and the class is registered in
  `App.cpp`.
- The menu is a SOUI-drawn `SMenuEx` from the empty `SMENU:menu_tabclose` template
  (`uires/smenu/menu_tabclose.xml`) with the item appended via `AppendMenu` — cross-platform,
  no native `TrackPopupMenu`, and it follows the theme. "Close %s" goes through `I18n::T()`.
- Verified by `tools/verify_tabctx_real.py` with a **real mouse**: right-click a non-current
  tab → menu window appears → real click on the item → the current tab is still open and the
  right-clicked file is gone from the title. PASS.

**Double-click the empty tab strip to create a document**: a left double-click on the empty
part of the tab header (right of the last tab) runs New, without interfering with
double-clicks on tabs themselves.

- Handled via `EVENT_ID_HANDLER(IDC_TABCTRL, EventMouseClick::EventID, OnTabMouseClick)`;
  only `clickId == MOUSE_LBTN_DBCLICK` counts.
- Hit test: `GetTitleRectPublic().PtInRect(pt)` confines the point to the tab header (not the
  editor page below), and `HitTestPublic(pt) < 0` confirms it is not on any tab. Both are
  exposed by `src/TabCtrlEx.h` (protected in the base class).
- **Coordinate pitfall**: in SOUI's HWND-less control tree, `EventMouseClick::pt`,
  `GetTitleRect()` and `HitTest()` all use **host client coordinates**. Subtracting the
  tab control's window origin `(1,97)` once put y=11 outside the title strip's y=97..123 and
  double-clicks never fired; using `pEvt->pt` directly is correct.
- Verified by `tools/verify_tabdbl.py` (real-mouse double-click on the empty area; the title
  becomes "新建 1" / "Untitled 1"). PASS.

**Three buttons at the right of the tab strip (◀ ▶ ▾)**: when tabs overflow the strip, three
22×26 buttons are always shown at the far right of the tab header:

- **◀** shifts the tab content right (`tabPos += 120`, clamped at 0) — reveals tabs hidden on
  the left;
- **▶** shifts it left (`tabPos -= 120`, clamped at `title width − total content width`) —
  reveals tabs hidden on the right;
- **▾** opens a SOUI-drawn `SMenuEx` (`SMENU:menu_tablist`, empty-root template) listing all
  open files with the current tab checked; clicking an item switches to it. Menu id = tab
  index + 1 (0 means "clicked outside to cancel").
- Layout: `tabbar_wrap` uses absolute positioning (not hbox); `tabctrl_ex` fills the row with
  `pos="0,0,-0,-0"` and the buttons overlay its right end with
  `pos="-66,0" / "-44,0" / "-22,0" size="22,26"`. The editor page still spans the full window
  width.
- `STabCtrlEx::GetTitleRect()` permanently reserves those 66 px at the right for hit
  testing, scroll bounds and auto-scroll-into-view. `WM_PAINT` must also be overridden:
  **the base class's message map registers `STabCtrl::OnPaint`, so merely overriding the C++
  virtual is never called** — the subclass adds its own
  `SOUI_MSG_MAP_BEGIN()/MSG_WM_PAINT_EX/SOUI_MSG_MAP_END()` and, after the base paint, covers
  the button area with the tab-strip background so the last tab never draws under the
  buttons.
- `EnsureTabVisible(nIndex)` (following HexEditor) computes the target tab's edges from
  natural widths on new/activate and adjusts `tabPos` so it is fully visible; hammering
  Ctrl+N until the strip fills keeps shifting tabs left, with the last tab always stopping
  left of the three buttons.
- Scroll bounds sum natural widths via `MeasureTabWidthPublic()` — `GetItemRect()` clips
  overflowing tabs and cannot be used. That measurement **must call `BeforePaintEx(pRT)`**
  first, or the measured widths are wrong.
- The buttons' PUA glyphs are replaced by generic symbols (◀ ▶ ☰) on non-Windows; tooltips
  are translated; skins follow the light/dark theme (`skin_caption_btn[_dark]`).
- Verified by scripted real-window captures: 15× Ctrl+N (last tab auto-shifts left, buttons
  clear, no overlap), `tools/verify_tabscroll.py` (PrintWindow pixel comparison; tabs move
  in both directions), `tools/verify_tabbuttons.py` (all three buttons respond; the ▾ menu
  opens and switches tabs).
- **Build pitfall**: Ninja does not always track dependencies on headers such as
  `TabCtrlEx.h`; if the exe timestamp does not change after a header edit, delete
  `build/CMakeFiles/CodeEditor.dir/src/*.obj` and rebuild fully, or you end up verifying a
  stale binary.

**View-menu toggles for the toolbar and status bar** (2026-12-04, consistent across all three
editors): HexEditor already had `IDM_VIEW_TOOLBAR=3007` / `OnActToggleToolbar()`; this round
gave CodeEditor and CodeEditor2 the same feature with unified command IDs
`CMD_VIEW_TOOLBAR=1318` and `CMD_VIEW_STATUSBAR=1319` (kept clear of the language-menu ID
range). The menu items live in `uires/smenu/menu_view.xml` with `check="1"` ("Show &toolbar" /
"Show &status bar"). The toggles switch both the `display` attribute and `SetVisible()`, so a
hidden bar frees its space completely (no leftover 38 px / 24 px band). `OnPopMenu()` calls
`UpdateMenuStates()`, which syncs both check marks from the bars' actual visibility via
`GetMenuEx(3)->CheckMenuItem(...)`; the state is not persisted — a restart restores the
defaults. Verified by `tools/verify_toolbar.py` / `tools/verify_statusbar.py` (two commands
each, PrintWindow pixel comparison of the affected strip; restored difference 0.000).

### 5.12 Floating scrollbars (Windows 11 style)

The editor does not use SOUI's layout-embedded scrollbars. Instead, `CCodeEditorCtrl` paints
its own overlay after `SScintillaView` has drawn (`sbWid="0"` tells SPanel to reserve no
space and draw nothing):

* Idle: a 6 px rounded capsule thumb; hover: widens to 14 px and shows the track plus arrow
  triangles at both ends — **the layout never changes and the text never reflows**. Works for
  both orientations.
* The thumb's travel range subtracts the end arrows (`SbThumbTrack()`), or the thumb would
  cover the top arrow at the top. **The idle state reserves the same inset even though no
  arrows are drawn**, otherwise the thumb jumps 14 px when the arrows appear on hover.
* Scroll position comes from `GetScrollBarInfo()` (`SyncScrollBars()` feeds the engine state
  into SPanel); dragging is forwarded with `ScrollToPos()` (SB_THUMBTRACK) —
  `SScintillaView::OnScroll` writes the position into `SIF_TRACKPOS` for THUMBTRACK before
  forwarding, but not for THUMBPOSITION.
* Mouse: hits on the scrollbar are consumed first (with `SetCapture` for the drag);
  everything else is passed to the base class, or a scrollbar press would be treated as the
  start of a text selection. The cursor stays an arrow during the drag (it would otherwise
  turn into an I-beam over the text).
* Two pitfalls: ① mouse coordinates from SOUI are in **host client coordinates** — subtract
  `GetClientRect().TopLeft()` before hit testing; ② `FillSolidRect/FillSolidRoundRect` go
  through `SColor(cr)`, whose **high byte is alpha** — theme colours are plain RGB, so blends
  must OR in `0xFF` first.
* Debug switch: `ED_FORCE_HOVER=1` locks the hover state (on this machine the foreground is
  often held by another process, the real cursor never enters the window and the system
  immediately posts `WM_MOUSELEAVE`), for automated screenshot verification.

**Mouse wheel works immediately after switching tabs** (2026-12-04): after clicking a tab,
focus used to stay on the tab header and the wheel did nothing until the editor was clicked
again (HexEditor never had this — all its tabs share one `CHexView`). Two causes: ① each tab
page has its own `SScintillaView`; hiding the old page returns focus to the host/tab header,
and `STabCtrlHeaderBinder::TabSelChanged()` sets focus to the tab header; ② a press on the
tab header takes SOUI's mouse capture, and `SwndContainerImpl::OnFrameMouseWheel()` delivers
the wheel to the capture window before the focus window. Fix: `OnTabSelChanged()` posts
`WM_APP+0x37`; `OnDeferredFocusEditor()` runs at the tail of the message loop, first
`m_pTab->ReleaseCapture()`, then `GetCurDoc()->GetEditor()->SetFocus()` — deferred by one
step so it lands after SOUI's event subscription and the press/release capture handling.
Verified by `tools/verify_tab_focus.py` (host-message tab switches + PrintWindow comparison
of the editing area). PASS.

## 6. Known Limitations

- **Chinese/English switching** uses SOUI's native translator (`translator.dll` +
  `ITranslatorMgr`). `uires/lang/lang_zh.xml` is the identity table and `lang_en.xml` holds
  135 English translations; both are registered at the `<lang>` node of `uires.idx`. XML
  `text` / `tip` / `title` attributes are re-translated automatically when a window is
  created and when `UM_SETLANGUAGE` arrives; dynamic C++ text is wrapped in `I18n::T(L"...")`.
  The switch lives under "View → 中文 / English" and is stored as `[View] Language` in
  `CodeEditor.ini`. Flow: `I18n::SetLanguage()` installs the new translator →
  `SHostMgr::DispatchMessage(UM_SETLANGUAGE)` broadcasts asynchronously → on `WM_APP+0x35`
  the main window refreshes tab titles, the window title and the status bar. Untitled
  documents ("新建 N") are generated in the current language, so a runtime switch leaves no
  Chinese residue.
- The Windows and Linux/macOS build paths both work; **Linux/macOS GUI behaviour has not been
  regression-tested item by item on real machines** (no Linux desktop environment locally,
  WSL blocked by security policy) — CI verifies compilation and linking only.
- On non-Windows, "Open Containing Folder" degrades to opening the folder (`xdg-open`)
  instead of selecting the file.
- "ANSI/GBK" encodings are treated as UTF-8 on non-Windows (swinx's `GetACP()` always
  returns `CP_UTF8`); convert GBK files to UTF-8 before opening them there.
- No spell checking or autocompletion (`SScintillaView` does have a completion popup, so
  this could be built on top).
- After a line break, only the previous line's indent is inherited — no smart indent such as
  adding a level after `{`.
- The Encoding menu changes the encoding **used when saving**; it does not reinterpret the
  bytes of an already-open file. To read a file with a different encoding, use
  File → Reload.
- The Find/Replace dialog is modal (Notepad++'s is modeless); editing resumes after it is
  closed.

## 7. License

This project is released under the [MIT License](LICENSE).

Third-party components keep their own licenses:

- [SOUI4](https://github.com/soui4/soui) — see the SOUI4 repository.
- [Scintilla](https://www.scintilla.org/) — the `.cxx` files under `src/lexers/` come from
  Scintilla 3.6.5 (HPND license, see `soui4/third-part/Scintilla/License.txt`); they are
  included only to supply the lexers that SOUI4's bundled Scintilla does not compile, with
  no functional modifications.
