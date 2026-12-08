#include "stdafx.h"
#include "EncodingUtil.h"

namespace
{
// 严格校验 UTF-8 合法性（拒绝过长编码、代理区、超出 U+10FFFF）
bool IsValidUtf8(const char* p, size_t n)
{
    size_t i = 0;
    while (i < n)
    {
        unsigned char c = (unsigned char)p[i];
        if (c < 0x80)
        {
            i++;
            continue;
        }
        int nTrail = 0;
        unsigned int cp = 0;
        if ((c & 0xE0) == 0xC0)
        {
            nTrail = 1;
            cp = c & 0x1F;
            if (cp < 2)
                return false; // 过长编码
        }
        else if ((c & 0xF0) == 0xE0)
        {
            nTrail = 2;
            cp = c & 0x0F;
        }
        else if ((c & 0xF8) == 0xF0)
        {
            nTrail = 3;
            cp = c & 0x07;
        }
        else
        {
            return false;
        }
        if (i + (size_t)nTrail >= n)
            return false;
        for (int k = 1; k <= nTrail; k++)
        {
            unsigned char t = (unsigned char)p[i + k];
            if ((t & 0xC0) != 0x80)
                return false;
            cp = (cp << 6) | (t & 0x3F);
        }
        if (nTrail == 2 && cp < 0x800)
            return false;
        if (nTrail == 3 && cp < 0x10000)
            return false;
        if (cp > 0x10FFFF)
            return false;
        if (cp >= 0xD800 && cp <= 0xDFFF)
            return false;
        i += (size_t)nTrail + 1;
    }
    return true;
}

static void AppendUtf8(std::string &out, unsigned int cp)
{
    if (cp < 0x80)
        out.push_back((char)cp);
    else if (cp < 0x800)
    {
        out.push_back((char)(0xC0 | (cp >> 6)));
        out.push_back((char)(0x80 | (cp & 0x3F)));
    }
    else if (cp < 0x10000)
    {
        out.push_back((char)(0xE0 | (cp >> 12)));
        out.push_back((char)(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back((char)(0x80 | (cp & 0x3F)));
    }
    else
    {
        out.push_back((char)(0xF0 | (cp >> 18)));
        out.push_back((char)(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back((char)(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back((char)(0x80 | (cp & 0x3F)));
    }
}

std::string WideToUtf8Impl(const wchar_t* psz, int nLen)
{
    if (!psz || nLen <= 0)
        return std::string();
#ifdef _WIN32
    // Windows: wchar_t 是 UTF-16 code unit，交给系统 API 正确处理代理对。
    int n = ::WideCharToMultiByte(CP_UTF8, 0, psz, nLen, NULL, 0, NULL, NULL);
    if (n <= 0)
        return std::string();
    std::string out((size_t)n, '\0');
    ::WideCharToMultiByte(CP_UTF8, 0, psz, nLen, &out[0], n, NULL, NULL);
    return out;
#else
    // POSIX: wchar_t 是 UTF-32 码点，直接手写编码，不依赖 locale。
    std::string out;
    out.reserve((size_t)nLen * 2);
    for (int i = 0; i < nLen; i++)
        AppendUtf8(out, (unsigned int)psz[i]);
    return out;
#endif
}

#ifndef _WIN32
// UTF-16 code units -> UTF-8，显式处理代理对（POSIX 下 wchar_t 是 4 字节，
// 不能像 Windows 那样把 code unit 直接塞进 wstring）。
static std::string Utf16BytesToUtf8(const unsigned char* p, size_t nBytes, bool bLE)
{
    std::string out;
    size_t i = 0;
    while (i + 1 < nBytes)
    {
        unsigned int u = bLE ? (unsigned int)(p[i] | (p[i + 1] << 8))
                             : (unsigned int)((p[i] << 8) | p[i + 1]);
        i += 2;
        unsigned int cp = u;
        if (u >= 0xD800 && u <= 0xDBFF && i + 1 < nBytes)
        {
            unsigned int lo = bLE ? (unsigned int)(p[i] | (p[i + 1] << 8))
                                  : (unsigned int)((p[i] << 8) | p[i + 1]);
            if (lo >= 0xDC00 && lo <= 0xDFFF)
            {
                cp = 0x10000 + ((u - 0xD800) << 10) + (lo - 0xDC00);
                i += 2;
            }
        }
        if (cp >= 0xD800 && cp <= 0xDFFF)
            cp = 0xFFFD; // 孤立代理
        AppendUtf8(out, cp);
    }
    return out;
}

// UTF-8 -> UTF-16 code units（不含 BOM）
static std::vector<unsigned short> Utf8ToUtf16Units(const std::string& utf8)
{
    std::vector<unsigned short> out;
    size_t i = 0;
    while (i < utf8.size())
    {
        unsigned char c = (unsigned char)utf8[i];
        unsigned int cp;
        int          need;
        if (c < 0x80)
        {
            cp = c;
            need = 0;
        }
        else if ((c & 0xE0) == 0xC0)
        {
            cp = c & 0x1F;
            need = 1;
        }
        else if ((c & 0xF0) == 0xE0)
        {
            cp = c & 0x0F;
            need = 2;
        }
        else if ((c & 0xF8) == 0xF0)
        {
            cp = c & 0x07;
            need = 3;
        }
        else
        {
            ++i;
            continue;
        }
        ++i;
        for (int k = 0; k < need && i < utf8.size(); k++, i++)
            cp = (cp << 6) | ((unsigned char)utf8[i] & 0x3F);
        if (cp >= 0x10000)
        {
            cp -= 0x10000;
            out.push_back((unsigned short)(0xD800 + (cp >> 10)));
            out.push_back((unsigned short)(0xDC00 + (cp & 0x3FF)));
        }
        else
        {
            out.push_back((unsigned short)cp);
        }
    }
    return out;
}
#endif // !_WIN32
} // namespace

namespace Enc
{
const wchar_t* GetName(EFileEncoding enc)
{
    switch (enc)
    {
    case ENC_ANSI:
        return L"ANSI";
    case ENC_UTF8:
        return L"UTF-8";
    case ENC_UTF8_BOM:
        return L"UTF-8 BOM";
    case ENC_UTF16LE:
        return L"UTF-16 LE";
    case ENC_UTF16BE:
        return L"UTF-16 BE";
    default:
        return L"UTF-8";
    }
}

const wchar_t* GetEolName(ELineEnding eol)
{
    switch (eol)
    {
    case EOL_CRLF:
        return L"CRLF";
    case EOL_LF:
        return L"LF";
    case EOL_CR:
        return L"CR";
    default:
        return L"CRLF";
    }
}

bool ReadAllBytes(const wchar_t* pszPath, std::vector<char>& out)
{
    out.clear();
    HANDLE hFile = ::CreateFileW(pszPath, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                                 OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE)
        return false;

    LARGE_INTEGER liSize = {0};
    if (!::GetFileSizeEx(hFile, &liSize))
    {
        ::CloseHandle(hFile);
        return false;
    }
    if (liSize.QuadPart > 0)
    {
        out.resize((size_t)liSize.QuadPart);
        size_t nReadTotal = 0;
        while (nReadTotal < out.size())
        {
            DWORD dwRead = 0;
            DWORD dwWant = (DWORD)((out.size() - nReadTotal) > 0x10000000
                                       ? 0x10000000
                                       : (out.size() - nReadTotal));
            if (!::ReadFile(hFile, &out[nReadTotal], dwWant, &dwRead, NULL) || dwRead == 0)
                break;
            nReadTotal += dwRead;
        }
        out.resize(nReadTotal);
    }
    ::CloseHandle(hFile);
    return true;
}

bool WriteAllBytes(const wchar_t* pszPath, const std::vector<char>& data)
{
    HANDLE hFile = ::CreateFileW(pszPath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                                 FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE)
        return false;

    bool bOk = true;
    size_t nWritten = 0;
    while (nWritten < data.size())
    {
        DWORD dwWrite = 0;
        DWORD dwWant =
            (DWORD)((data.size() - nWritten) > 0x10000000 ? 0x10000000 : (data.size() - nWritten));
        if (!::WriteFile(hFile, &data[nWritten], dwWant, &dwWrite, NULL) || dwWrite == 0)
        {
            bOk = false;
            break;
        }
        nWritten += dwWrite;
    }
    ::CloseHandle(hFile);
    return bOk;
}

EFileEncoding Detect(const std::vector<char>& data, size_t& nBomLen)
{
    nBomLen = 0;
    const size_t n = data.size();
    if (n >= 3 && (unsigned char)data[0] == 0xEF && (unsigned char)data[1] == 0xBB &&
        (unsigned char)data[2] == 0xBF)
    {
        nBomLen = 3;
        return ENC_UTF8_BOM;
    }
    if (n >= 2 && (unsigned char)data[0] == 0xFF && (unsigned char)data[1] == 0xFE)
    {
        nBomLen = 2;
        return ENC_UTF16LE;
    }
    if (n >= 2 && (unsigned char)data[0] == 0xFE && (unsigned char)data[1] == 0xFF)
    {
        nBomLen = 2;
        return ENC_UTF16BE;
    }
    // 无 BOM：合法 UTF-8 就按 UTF-8，否则按本地代码页（GBK）
    if (n == 0 || IsValidUtf8(data.data(), n))
        return ENC_UTF8;
    return ENC_ANSI;
}

bool ToUtf8(const std::vector<char>& data, EFileEncoding enc, std::string& outUtf8)
{
    outUtf8.clear();
    size_t nBom = 0;
    if (enc == ENC_UTF8_BOM)
        nBom = 3;
    else if (enc == ENC_UTF16LE || enc == ENC_UTF16BE)
        nBom = 2;

    if (enc == ENC_UTF8 || enc == ENC_UTF8_BOM)
    {
        if (data.size() > nBom)
            outUtf8.assign(data.begin() + nBom, data.end());
        return true;
    }

    if (enc == ENC_UTF16LE || enc == ENC_UTF16BE)
    {
        const size_t nBytes = data.size() - nBom;
        if (nBytes < 2)
            return true;
        const unsigned char* p = (const unsigned char*)data.data() + nBom;
#ifdef _WIN32
        // Windows: wchar_t 是 UTF-16 code unit，逐个拷入即可（代理对天然保留）。
        size_t nChars = nBytes / 2;
        std::wstring wstr(nChars, L'\0');
        for (size_t i = 0; i < nChars; i++)
        {
            wchar_t lo = enc == ENC_UTF16LE ? p[i * 2] : p[i * 2 + 1];
            wchar_t hi = enc == ENC_UTF16LE ? p[i * 2 + 1] : p[i * 2];
            wstr[i] = (wchar_t)((unsigned short)lo | ((unsigned short)hi << 8));
        }
        outUtf8 = WideToUtf8Impl(wstr.c_str(), (int)wstr.size());
#else
        // POSIX: 显式解 UTF-16 代理对 -> UTF-32 码点 -> UTF-8。
        outUtf8 = Utf16BytesToUtf8(p, nBytes, enc == ENC_UTF16LE);
#endif
        return true;
    }

    // ANSI：本地代码页 -> 宽字符 -> UTF-8
    if (data.empty())
        return true;
    int nWide = ::MultiByteToWideChar(CP_ACP, 0, data.data(), (int)data.size(), NULL, 0);
    if (nWide <= 0)
        return false;
    std::wstring wstr((size_t)nWide, L'\0');
    ::MultiByteToWideChar(CP_ACP, 0, data.data(), (int)data.size(), &wstr[0], nWide);
    outUtf8 = WideToUtf8Impl(wstr.c_str(), (int)wstr.size());
    return true;
}

bool FromUtf8(const std::string& utf8, EFileEncoding enc, std::vector<char>& out)
{
    out.clear();
    if (enc == ENC_UTF8 || enc == ENC_UTF8_BOM)
    {
        if (enc == ENC_UTF8_BOM)
        {
            out.push_back((char)0xEF);
            out.push_back((char)0xBB);
            out.push_back((char)0xBF);
        }
        out.insert(out.end(), utf8.begin(), utf8.end());
        return true;
    }

    if (utf8.empty())
        return true;

    int nWide = ::MultiByteToWideChar(CP_UTF8, 0, utf8.data(), (int)utf8.size(), NULL, 0);
    if (nWide <= 0)
        return false;
    std::wstring wstr((size_t)nWide, L'\0');
    ::MultiByteToWideChar(CP_UTF8, 0, utf8.data(), (int)utf8.size(), &wstr[0], nWide);

    if (enc == ENC_UTF16LE || enc == ENC_UTF16BE)
    {
        const bool bLE = (enc == ENC_UTF16LE);
        out.push_back((char)(bLE ? 0xFF : 0xFE));
        out.push_back((char)(bLE ? 0xFE : 0xFF));
#ifdef _WIN32
        out.reserve(out.size() + wstr.size() * 2);
        for (size_t i = 0; i < wstr.size(); i++)
        {
            unsigned short u = (unsigned short)wstr[i];
            char lo = (char)(u & 0xFF);
            char hi = (char)((u >> 8) & 0xFF);
            if (bLE)
            {
                out.push_back(lo);
                out.push_back(hi);
            }
            else
            {
                out.push_back(hi);
                out.push_back(lo);
            }
        }
#else
        // POSIX: wstr 是 UTF-32 码点，必须重新编码成 UTF-16（含代理对）。
        std::vector<unsigned short> units = Utf8ToUtf16Units(utf8);
        out.reserve(out.size() + units.size() * 2);
        for (size_t i = 0; i < units.size(); i++)
        {
            unsigned short u = units[i];
            if (bLE)
            {
                out.push_back((char)(u & 0xFF));
                out.push_back((char)((u >> 8) & 0xFF));
            }
            else
            {
                out.push_back((char)((u >> 8) & 0xFF));
                out.push_back((char)(u & 0xFF));
            }
        }
#endif
        return true;
    }

    // ANSI
    int nBytes =
        ::WideCharToMultiByte(CP_ACP, 0, wstr.c_str(), (int)wstr.size(), NULL, 0, NULL, NULL);
    if (nBytes <= 0)
        return false;
    out.resize((size_t)nBytes);
    ::WideCharToMultiByte(CP_ACP, 0, wstr.c_str(), (int)wstr.size(), &out[0], nBytes, NULL, NULL);
    return true;
}

ELineEnding DetectEol(const std::string& utf8)
{
    size_t nCrlf = 0, nLf = 0, nCr = 0;
    for (size_t i = 0; i < utf8.size(); i++)
    {
        if (utf8[i] == '\r')
        {
            if (i + 1 < utf8.size() && utf8[i + 1] == '\n')
            {
                nCrlf++;
                i++;
            }
            else
            {
                nCr++;
            }
        }
        else if (utf8[i] == '\n')
        {
            nLf++;
        }
    }
    if (nCrlf >= nLf && nCrlf >= nCr)
        return EOL_CRLF;
    if (nLf >= nCr)
        return EOL_LF;
    return EOL_CR;
}

std::string ConvertEol(const std::string& text, ELineEnding eol)
{
    std::string out;
    out.reserve(text.size() + text.size() / 16 + 16);
    for (size_t i = 0; i < text.size(); i++)
    {
        char c = text[i];
        if (c == '\r')
        {
            // CRLF 与 CR 都归一成 LF 再按目标风格展开
            if (i + 1 < text.size() && text[i + 1] == '\n')
                i++;
            c = '\n';
        }
        if (c != '\n')
        {
            out.push_back(c);
            continue;
        }
        if (eol == EOL_CRLF)
        {
            out.push_back('\r');
            out.push_back('\n');
        }
        else if (eol == EOL_CR)
        {
            out.push_back('\r');
        }
        else
        {
            out.push_back('\n');
        }
    }
    return out;
}

std::wstring Utf8ToWide(const std::string& utf8)
{
    if (utf8.empty())
        return std::wstring();
#ifdef _WIN32
    int n = ::MultiByteToWideChar(CP_UTF8, 0, utf8.data(), (int)utf8.size(), NULL, 0);
    if (n <= 0)
        return std::wstring();
    std::wstring out((size_t)n, L'\0');
    ::MultiByteToWideChar(CP_UTF8, 0, utf8.data(), (int)utf8.size(), &out[0], n);
    return out;
#else
    // POSIX: wchar_t 是 UTF-32 码点，手写解码，不依赖 locale。
    std::wstring out;
    out.reserve(utf8.size());
    size_t i = 0;
    while (i < utf8.size())
    {
        unsigned char c = (unsigned char)utf8[i];
        unsigned int  cp;
        int           need;
        if (c < 0x80)
        {
            cp = c;
            need = 0;
        }
        else if ((c & 0xE0) == 0xC0)
        {
            cp = c & 0x1F;
            need = 1;
        }
        else if ((c & 0xF0) == 0xE0)
        {
            cp = c & 0x0F;
            need = 2;
        }
        else if ((c & 0xF8) == 0xF0)
        {
            cp = c & 0x07;
            need = 3;
        }
        else
        {
            ++i;
            continue;
        }
        ++i;
        for (int k = 0; k < need && i < utf8.size(); k++, i++)
            cp = (cp << 6) | ((unsigned char)utf8[i] & 0x3F);
        out.push_back((wchar_t)cp);
    }
    return out;
#endif
}

std::string WideToUtf8(const std::wstring& wide)
{
    return WideToUtf8Impl(wide.c_str(), (int)wide.size());
}
} // namespace Enc
