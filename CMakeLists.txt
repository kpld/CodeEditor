#
# CodeEditor - 基于 SOUI4 + Scintilla 的跨平台代码编辑器
#
# SOUI4 源码位于 soui4/（git 仓库，含 swinx 子模块）。
# 官方仓库：https://gitee.com/setoutsoft/soui4
#
# 构建（Windows, VS 2022）:
#   cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
#   cmake --build build --target CodeEditor
#   或直接运行 build.bat（内置 MSVC 环境，无需注册表）
#
# 构建（Linux / macOS）:
#   cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
#   cmake --build build --target CodeEditor -j$(nproc)
#
cmake_minimum_required(VERSION 3.16)
project(CodeEditor LANGUAGES C CXX)

# ---------------------------------------------------------------------------
# 构建配置
# ---------------------------------------------------------------------------
set(CMAKE_CONFIGURATION_TYPES Debug Release)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "构建类型" FORCE)
endif()

set(SOUI4_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/soui4" CACHE PATH "SOUI4 源码根目录")
if(NOT EXISTS "${SOUI4_ROOT}/CMakeLists.txt")
    message(FATAL_ERROR
        "未找到 SOUI4 源码：${SOUI4_ROOT}\n"
        "请先克隆：git clone https://gitee.com/setoutsoft/soui4.git soui4\n"
        "并初始化 swinx 子模块（见 README）。")
endif()

# ---------------------------------------------------------------------------
# SOUI4 选项：必须在 add_subdirectory 之前设置
# 与 HexEditor 保持一致：内部字符串用 wchar_t，按 Unicode 构建。
# WCHAR_SIZE 不要在这里手动定义：SOUI4 自己会按平台设 2/4，
# 硬编码 2 会让 Linux 下 wchar_t(4 字节) 与字符串内部宽度不一致。
# ---------------------------------------------------------------------------
add_definitions(-DUNICODE -D_UNICODE)
set(SOUI_WCHAR_AS_DEFAULT ON CACHE BOOL "" FORCE)
set(SOUI_USE_UNICODE ON CACHE BOOL "" FORCE)

set(SOUI_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
set(SOUI_BUILD_GAMES OFF CACHE BOOL "" FORCE)
set(SOUI_BUILD_TOOLS OFF CACHE BOOL "" FORCE)
set(SOUI_BUILD_HTTPCLIENT OFF CACHE BOOL "" FORCE)
set(SOUI_BUILD_WS OFF CACHE BOOL "" FORCE)
set(SOUI_ENABLE_SPY OFF CACHE BOOL "" FORCE)
# 多语言：SOUI 的 translator.dll 提供 ITranslatorMgr（中英文切换必需）
set(SOUI_BUILD_TRANSLATOR ON CACHE BOOL "" FORCE)

add_subdirectory("${SOUI4_ROOT}" "${CMAKE_BINARY_DIR}/soui4")

# ---------------------------------------------------------------------------
# 源码清单
# CONFIGURE_DEPENDS：新增 .cpp / .cxx 时自动重新 configure
# ---------------------------------------------------------------------------
file(GLOB_RECURSE APP_HEADERS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.h")
file(GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
file(GLOB_RECURSE LEXER_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/lexers/*.cxx")

set(APP_RC "${CMAKE_CURRENT_SOURCE_DIR}/src/CodeEditor.rc")
if(WIN32 AND EXISTS "${APP_RC}")
    list(APPEND APP_SOURCES "${APP_RC}")
endif()

source_group("Header Files" FILES ${APP_HEADERS})
source_group("Source Files" FILES ${APP_SOURCES})
source_group("Scintilla Lexers" FILES ${LEXER_SOURCES})

# ---------------------------------------------------------------------------
# 可执行文件
# ---------------------------------------------------------------------------
if(WIN32)
    set(APP_EXE_OPTION WIN32)
else()
    set(APP_EXE_OPTION "")
endif()
add_executable(CodeEditor ${APP_EXE_OPTION} ${APP_HEADERS} ${APP_SOURCES} ${LEXER_SOURCES})

target_include_directories(CodeEditor PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${SOUI4_ROOT}/SOUI/include"
    "${SOUI4_ROOT}/utilities/include"
    "${SOUI4_ROOT}/components"
    "${SOUI4_ROOT}/controls.extend"
    "${SOUI4_ROOT}/third-part/Scintilla/include"
    "${SOUI4_ROOT}/third-part/Scintilla/src"
    "${SOUI4_ROOT}/third-part/Scintilla/lexlib"
    "${CMAKE_BINARY_DIR}/soui4/config"
)
if(NOT WIN32)
    # soui4 顶层通过 include_directories() 加的 swinx/include 只在其目录作用域生效，
    # 不会传播到本工程，必须显式补上，否则 souistd.h 找不到 windows.h。
    target_include_directories(CodeEditor PRIVATE "${SOUI4_ROOT}/swinx/include")
endif()

target_compile_definitions(CodeEditor PRIVATE UNICODE _UNICODE)

if(MSVC)
    # 源码为 UTF-8（含中文字面量），必须显式告诉 MSVC
    target_compile_options(CodeEditor PRIVATE /utf-8)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    # -fpermissive 是 GCC 专属；Clang/AppleClang 不认
    target_compile_options(CodeEditor PRIVATE -fpermissive)
endif()

# soui4：内核 dll；utilities4：工具库；ExtendCtrls：扩展控件（含 SScintillaView）
target_link_libraries(CodeEditor PRIVATE soui4 utilities4 ExtendCtrls Scintilla)

# 保证运行时需要的库都被构建出来（与本 exe 输出到同一目录）
add_dependencies(CodeEditor soui4 ExtendCtrls soui-sys-resource translator)
foreach(_dep render-skia imgdecoder-stb)
    if(TARGET ${_dep})
        add_dependencies(CodeEditor ${_dep})
    endif()
endforeach()

set(_CODEEDITOR_OUT_DIR "${CMAKE_BINARY_DIR}/bin")
set_target_properties(CodeEditor PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${_CODEEDITOR_OUT_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${_CODEEDITOR_OUT_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${_CODEEDITOR_OUT_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${_CODEEDITOR_OUT_DIR}"
    CXX_STANDARD 11
    CXX_STANDARD_REQUIRED ON
    VS_DEBUGGER_WORKING_DIRECTORY "${_CODEEDITOR_OUT_DIR}"
    FOLDER "."
)

# ---------------------------------------------------------------------------
# 系统资源：Windows 用 DLL，其他平台用 zip（入口代码里按平台选择加载方式）
# ---------------------------------------------------------------------------
if(WIN32)
    add_custom_command(TARGET CodeEditor POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:soui-sys-resource>
            $<TARGET_FILE_DIR:CodeEditor>/
        COMMENT "copy soui-sys-resource.dll")
else()
    add_custom_command(TARGET CodeEditor POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${SOUI4_ROOT}/soui-sys-resource.zip"
            $<TARGET_FILE_DIR:CodeEditor>/
        COMMENT "copy soui-sys-resource.zip")
endif()

# ---------------------------------------------------------------------------
# 应用资源：uires 整目录同步（新增 XML 无需重新 configure）
# ---------------------------------------------------------------------------
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/uires/uires.idx")
    add_custom_target(codeeditor-uires ALL
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/uires"
            "${_CODEEDITOR_OUT_DIR}/uires"
        COMMENT "sync uires")
    add_dependencies(CodeEditor codeeditor-uires)
endif()
