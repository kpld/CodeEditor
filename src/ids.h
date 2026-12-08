#pragma once

// ===========================================================================
// 控件 ID（与 uires/layout/*.xml 中的 id 属性一一对应）
// ===========================================================================
enum ECtrlId
{
    IDC_MENUBAR      = 3001,
    IDC_TOOLBAR      = 3002,
    IDC_TABCTRL      = 3003,
    IDC_STATUS_POS   = 3004,
    IDC_STATUS_SEL   = 3005,
    IDC_STATUS_LEN   = 3006,
    IDC_STATUS_ENC   = 3007,
    IDC_STATUS_EOL   = 3008,
    IDC_STATUS_LANG  = 3009,
    IDC_STATUS_MODE  = 3010,
    IDC_STATUS_ZOOM  = 3011,
    IDC_BTN_MIN      = 4001,
    IDC_BTN_MAX      = 4002,
    IDC_BTN_RESTORE  = 4003,
    IDC_BTN_CLOSE    = 4004,

    // ---- 查找/替换对话框 ----
    IDC_EDIT_FIND     = 5001,
    IDC_EDIT_REPLACE  = 5002,
    IDC_CHK_CASE      = 5003,
    IDC_CHK_WHOLE     = 5004,
    IDC_CHK_REGEX     = 5005,
    IDC_FIND_NEXT     = 5011,
    IDC_FIND_PREV     = 5012,
    IDC_REPLACE       = 5013,
    IDC_REPLACE_ALL   = 5014,
    IDC_FIND_CLOSE    = 5015,

    // ---- 通用输入框 ----
    IDC_INPUT_EDIT    = 6001,
    IDC_INPUT_OK      = 6002,
    IDC_INPUT_CANCEL  = 6003,
};

// ===========================================================================
// 命令 ID（菜单项 id 与工具栏 item id 共用同一套命令，统一分发）
// ===========================================================================
enum ECommandId
{
    // ---- 文件 ----
    CMD_FILE_NEW        = 1001,
    CMD_FILE_OPEN       = 1002,
    CMD_FILE_RELOAD     = 1003,
    CMD_FILE_SAVE       = 1004,
    CMD_FILE_SAVEAS     = 1005,
    CMD_FILE_SAVEALL    = 1006,
    CMD_FILE_CLOSE      = 1007,
    CMD_FILE_CLOSEALL   = 1008,
    CMD_FILE_CLOSEOTHER = 1009,
    CMD_FILE_OPENFOLDER = 1010,
    CMD_FILE_EXIT       = 1099,

    // ---- 编辑 ----
    CMD_EDIT_UNDO       = 1101,
    CMD_EDIT_REDO       = 1102,
    CMD_EDIT_CUT        = 1103,
    CMD_EDIT_COPY       = 1104,
    CMD_EDIT_PASTE      = 1105,
    CMD_EDIT_DELETE     = 1106,
    CMD_EDIT_SELECTALL  = 1107,
    CMD_EDIT_DUP_LINE   = 1108,
    CMD_EDIT_DEL_LINE   = 1109,
    CMD_EDIT_MOVEUP     = 1110,
    CMD_EDIT_MOVEDOWN   = 1111,
    CMD_EDIT_COMMENT    = 1112,
    CMD_EDIT_BLOCKCOMMENT = 1113,
    CMD_EDIT_UPPER      = 1114,
    CMD_EDIT_LOWER      = 1115,
    CMD_EDIT_INDENT     = 1116,
    CMD_EDIT_OUTDENT    = 1117,
    CMD_EDIT_TRIM       = 1118,

    // ---- 搜索 ----
    CMD_SEARCH_FIND     = 1201,
    CMD_SEARCH_NEXT     = 1202,
    CMD_SEARCH_PREV     = 1203,
    CMD_SEARCH_REPLACE  = 1204,
    CMD_SEARCH_GOTO     = 1205,
    CMD_SEARCH_MARKALL  = 1206,

    // ---- 视图 ----
    CMD_VIEW_LINENUM    = 1301,
    CMD_VIEW_WRAP       = 1302,
    CMD_VIEW_WHITESPACE = 1303,
    CMD_VIEW_GUIDES     = 1304,
    CMD_VIEW_CARETLINE  = 1305,
    CMD_VIEW_ZOOMIN     = 1306,
    CMD_VIEW_ZOOMOUT    = 1307,
    CMD_VIEW_ZOOMRESET  = 1308,
    CMD_VIEW_THEME_LIGHT = 1309,
    CMD_VIEW_THEME_DARK = 1310,
    CMD_VIEW_FULLSCREEN = 1311,
    CMD_VIEW_FOLDMARGIN = 1312,
    CMD_VIEW_FOLD_TOGGLE = 1313,
    CMD_VIEW_FOLD_ALL = 1314,
    CMD_VIEW_UNFOLD_ALL = 1315,
    CMD_VIEW_LANG_ZH    = 1316,
    CMD_VIEW_LANG_EN    = 1317,
    CMD_VIEW_TOOLBAR    = 1318,
    CMD_VIEW_STATUSBAR  = 1319,

    // ---- 语言：CMD_LANG_BASE + 语言表下标（见 LangDef.cpp）----
    CMD_LANG_BASE       = 1400,

    // ---- 编码 ----
    CMD_ENC_UTF8        = 1501,
    CMD_ENC_UTF8_BOM    = 1502,
    CMD_ENC_ANSI        = 1503,
    CMD_ENC_UTF16LE     = 1504,
    CMD_ENC_UTF16BE     = 1505,
    CMD_EOL_CRLF        = 1506,
    CMD_EOL_LF          = 1507,
    CMD_EOL_CR          = 1508,

    // ---- 帮助 ----
    CMD_HELP_ABOUT      = 1601,

    // ---- 标签页（仅快捷键使用）----
    CMD_TAB_NEXT        = 1701,
    CMD_TAB_PREV        = 1702,
};

// 语言菜单项数量（uires/smenu/menu_language.xml 中的条目数）
#define LANG_MENU_COUNT 72
