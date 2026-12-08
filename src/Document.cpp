#include "stdafx.h"
#include "Document.h"

#include "CodeEditorCtrl.h"
#include "I18n.h"
#include "LangDef.h"

CDocument::CDocument()
    : m_nUntitledSeq(0)
    , m_enc(ENC_UTF8)
    , m_eol(EOL_CRLF)
    , m_nLang(0)
    , m_pEditor(NULL)
{
}

CDocument::~CDocument()
{
}

void CDocument::SetEditor(CCodeEditorCtrl *pEditor)
{
    m_pEditor = pEditor;
}

void CDocument::SetPath(const std::wstring &strPath)
{
    m_strPath = strPath;
}

std::wstring CDocument::UntitledTitle() const
{
    if (m_nUntitledSeq > 0)
    {
        wchar_t sz[64] = {0};
        swprintf(sz, 64, I18n::T(L"新建 %d"), m_nUntitledSeq);
        return std::wstring(sz);
    }
    return m_strUntitledName;
}

std::wstring CDocument::GetFileName() const
{
    if (m_strPath.empty())
        return UntitledTitle();

    const wchar_t *pszName = m_strPath.c_str();
    for (const wchar_t *p = m_strPath.c_str(); *p; ++p)
    {
        if (*p == L'\\' || *p == L'/')
            pszName = p + 1;
    }
    return std::wstring(pszName);
}

std::wstring CDocument::GetTabTitle() const
{
    std::wstring strName = GetFileName();
    if (IsModified())
        strName = L"*" + strName;
    return strName;
}

std::wstring CDocument::GetWindowTitle() const
{
    std::wstring strName = m_strPath.empty() ? UntitledTitle() : m_strPath;
    if (IsModified())
        strName += L" *";
    return strName;
}

bool CDocument::IsModified() const
{
    return m_pEditor && m_pEditor->IsModified();
}

void CDocument::MarkSaved()
{
    if (m_pEditor)
        m_pEditor->MarkSavePoint();
}

bool CDocument::LoadFromFile(const std::wstring &strPath, std::wstring &strError)
{
    std::vector<char> data;
    if (!Enc::ReadAllBytes(strPath.c_str(), data))
    {
        strError = std::wstring(I18n::T(L"无法读取文件：")) + strPath;
        return false;
    }

    size_t         nBomLen = 0;
    EFileEncoding  enc = Enc::Detect(data, nBomLen);
    std::string    utf8;
    if (!Enc::ToUtf8(data, enc, utf8))
    {
        strError = std::wstring(I18n::T(L"文件编码无法识别：")) + strPath;
        return false;
    }

    m_strPath = strPath;
    m_enc = enc;
    m_eol = Enc::DetectEol(utf8);

    if (m_pEditor)
    {
        m_pEditor->SetTextUtf8(utf8);
        m_pEditor->SetEolMode(m_eol);
    }
    return true;
}

bool CDocument::SaveToFile(const std::wstring &strPath, std::wstring &strError)
{
    if (!m_pEditor)
    {
        strError = I18n::T(L"内部错误：编辑器未初始化");
        return false;
    }

    std::string utf8 = m_pEditor->GetTextUtf8();
    std::vector<char> data;
    if (!Enc::FromUtf8(utf8, m_enc, data))
    {
        strError = I18n::T(L"编码转换失败");
        return false;
    }

    if (!Enc::WriteAllBytes(strPath.c_str(), data))
    {
        strError = std::wstring(I18n::T(L"无法写入文件：")) + strPath;
        return false;
    }

    m_strPath = strPath;
    MarkSaved();
    return true;
}

bool CDocument::Save(std::wstring &strError)
{
    if (m_strPath.empty())
    {
        strError = I18n::T(L"尚未指定文件名");
        return false;
    }
    return SaveToFile(m_strPath, strError);
}
