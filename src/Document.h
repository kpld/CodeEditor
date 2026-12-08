#pragma once

#include <string>

#include "EncodingUtil.h"

class CCodeEditorCtrl;

/**
 * @class CDocument
 * @brief 一个文档 = 一个标签页 + 一个编辑器控件 + 文件元信息（路径/编码/换行符/语言）
 */
class CDocument
{
  public:
    CDocument();
    ~CDocument();

    // ---- 文件读写 ----
    bool LoadFromFile(const std::wstring &strPath, std::wstring &strError);
    bool SaveToFile(const std::wstring &strPath, std::wstring &strError);
    bool Save(std::wstring &strError);

    // ---- 编辑器绑定 ----
    void             SetEditor(CCodeEditorCtrl *pEditor);
    CCodeEditorCtrl *GetEditor() const
    {
        return m_pEditor;
    }

    // ---- 基本信息 ----
    const std::wstring &GetPath() const
    {
        return m_strPath;
    }
    void SetPath(const std::wstring &strPath);
    bool IsUntitled() const
    {
        return m_strPath.empty();
    }
    std::wstring GetFileName() const;    // 不含路径
    std::wstring GetTabTitle() const;    // 标签标题（带 * 修改标记）
    std::wstring GetWindowTitle() const; // 窗口标题（完整路径 + 修改标记）
    void         SetUntitledName(const std::wstring &strName)
    {
        m_strUntitledName = strName;
    }
    void SetUntitledSeq(int nSeq)
    {
        m_nUntitledSeq = nSeq;
    }

    EFileEncoding GetEncoding() const
    {
        return m_enc;
    }
    void SetEncoding(EFileEncoding enc)
    {
        m_enc = enc;
    }
    ELineEnding GetEol() const
    {
        return m_eol;
    }
    void SetEol(ELineEnding eol)
    {
        m_eol = eol;
    }

    int  GetLanguage() const
    {
        return m_nLang;
    }
    void SetLanguage(int nLang)
    {
        m_nLang = nLang;
    }

    bool IsModified() const;
    void MarkSaved();

  private:
    std::wstring UntitledTitle() const; // 按当前语言生成“新建 N”

    std::wstring     m_strPath;
    std::wstring     m_strUntitledName;
    int              m_nUntitledSeq;  // >0 时按当前语言动态生成“新建 N”
    EFileEncoding    m_enc;
    ELineEnding      m_eol;
    int              m_nLang;
    CCodeEditorCtrl *m_pEditor;
};
