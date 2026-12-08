#pragma once

#include "stdafx.h"

// STabCtrl 的 GetItemRect 是 protected；标签右键菜单需要按真实标签宽度/DPI
// 命中具体标签，这里派生一个小类把它暴露出来。照 HexEditor 的做法。
class STabCtrlEx : public STabCtrl
{
    DEF_SOBJECT(STabCtrl, L"tabctrl_ex")
  public:
    BOOL GetItemRectPublic(int nIndex, CRect &rcItem) const
    {
        return GetItemRect(nIndex, rcItem);
    }
    // 标签头矩形（只在标题条内双击才算“标签栏空白区”，不含下方的编辑器页面）
    CRect GetTitleRectPublic() const
    {
        return GetTitleRect();
    }

    // 标签头右端 66px 是 ◀/▶/▾ 按钮区：标签排布、命中、自动滚入都按这段宽度算。
    // 页面矩形只看标签头高度，所以编辑区仍然铺满整个 tabctrl 宽度。
    virtual CRect GetTitleRect() const override
    {
        CRect rc = STabCtrl::GetTitleRect();
        rc.right -= 66;
        if (rc.right < rc.left)
            rc.right = rc.left;
        return rc;
    }

    // 基类的 OnPaint 在某些溢出场景下会把最后一个标签画到按钮区。
    // 画完基类内容后，用标签条底色把右端按钮区盖干净；SButton 兄弟节点随后绘制，
    // 因此按钮始终在最上层，标签文字不会和按钮重叠。
    void OnPaint(IRenderTarget *pRT)
    {
        STabCtrl::OnPaint(pRT);
        CRect rcClient;
        GetClientRect(rcClient);
        CRect rcCover(rcClient.right - 66, rcClient.top,
                      rcClient.right, rcClient.top + GetTitleRect().Height());
        SAutoRefPtr<IBrushS> brush, oldBrush;
        if (S_OK == pRT->CreateSolidColorBrush(GetStyle().m_crBg, &brush))
        {
            pRT->SelectObject(brush, (IRenderObj **)&oldBrush);
            pRT->FillRectangle(rcCover);
            pRT->SelectObject(oldBrush, NULL);
        }
    }

    // pt 为 tabctrl 客户区坐标，命中某个标签返回索引，否则 -1
    int HitTestPublic(CPoint pt)
    {
        return HitTest(pt);
    }
    // 标签自然宽度（用于计算内容总宽、滚动边界；GetItemRect 会裁剪溢出部分）
    int MeasureTabWidthPublic(int nIndex) const
    {
        SAutoRefPtr<IRenderTarget> pRT;
        GETRENDERFACTORY->CreateRenderTarget(&pRT);
        BeforePaintEx(pRT);
        return MeasureTabWidth(pRT, nIndex);
    }

    // 基类的 WM_PAINT 走消息映射表，单纯 override OnPaint 不会被调用，
    // 必须在派生类里重新登记 WM_PAINT；未处理的消息由 SOUI_MSG_MAP_END 自动链回基类。
    SOUI_MSG_MAP_BEGIN()
        MSG_WM_PAINT_EX(OnPaint)
    SOUI_MSG_MAP_END()
};
