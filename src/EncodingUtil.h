#pragma once

#include <string>
#include <vector>

// 文件编码（编辑器内部统一使用 UTF-8，读写文件时按此编码转换）
enum EFileEncoding
{
    ENC_ANSI = 0, // 系统本地代码页（简体中文下为 GBK）
    ENC_UTF8,     // UTF-8 无 BOM
    ENC_UTF8_BOM, // UTF-8 带 BOM
    ENC_UTF16LE,
    ENC_UTF16BE,
    ENC_COUNT
};

// 换行符
enum ELineEnding
{
    EOL_CRLF = 0,
    EOL_LF,
    EOL_CR,
    EOL_COUNT
};

namespace Enc
{
const wchar_t* GetName(EFileEncoding enc);
const wchar_t* GetEolName(ELineEnding eol);

// 读取/写入文件原始字节
bool ReadAllBytes(const wchar_t* pszPath, std::vector<char>& out);
bool WriteAllBytes(const wchar_t* pszPath, const std::vector<char>& data);

// 检测编码；nBomLen 返回 BOM 字节数（无 BOM 为 0）
EFileEncoding Detect(const std::vector<char>& data, size_t& nBomLen);

// 原始字节 -> UTF-8（编辑器内部表示）
bool ToUtf8(const std::vector<char>& data, EFileEncoding enc, std::string& outUtf8);

// UTF-8 -> 目标编码的字节流（按需写入 BOM）
bool FromUtf8(const std::string& utf8, EFileEncoding enc, std::vector<char>& out);

// 统计文本中出现最多的换行符
ELineEnding DetectEol(const std::string& utf8);

// 把文本里的换行统一成指定风格（用于“转换换行符”命令）
std::string ConvertEol(const std::string& text, ELineEnding eol);

// UTF-8 <-> 宽字符
std::wstring Utf8ToWide(const std::string& utf8);
std::string  WideToUtf8(const std::wstring& wide);
} // namespace Enc
