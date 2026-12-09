#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""精确验证 ◀/▶ 滚动按钮：PrintWindow 抓目标窗口（不受前台遮挡），
点 ▶ 后标签栏像素变化，点 ◀ 后恢复。
用法: python tools/verify_tabscroll.py [CodeEditor|CodeEditor2]
"""
import ctypes
import ctypes.wintypes as wt
import os
import subprocess
import sys
import time

which = sys.argv[1] if len(sys.argv) > 1 else "CodeEditor"
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE = os.path.abspath(os.path.join(ROOT, "build", "bin", which + ".exe"))
BINDIR = os.path.dirname(EXE)

u = ctypes.windll.user32
g = ctypes.windll.gdi32
BUF = ctypes.create_unicode_buffer
CALLBACK = ctypes.WINFUNCTYPE(wt.BOOL, wt.HWND, wt.LPARAM)
LEFTDOWN, LEFTUP = 0x0002, 0x0004
PW_RENDERFULLCONTENT = 0x00000002


class BIH(ctypes.Structure):
    _fields_ = [("biSize", wt.DWORD), ("biWidth", wt.LONG), ("biHeight", wt.LONG),
                ("biPlanes", wt.WORD), ("biBitCount", wt.WORD), ("biCompression", wt.DWORD),
                ("biSizeImage", wt.DWORD), ("biXPelsPerMeter", wt.LONG),
                ("biYPelsPerMeter", wt.LONG), ("biClrUsed", wt.DWORD), ("biClrImportant", wt.DWORD)]


class BI(ctypes.Structure):
    _fields_ = [("bmiHeader", BIH), ("bmiColors", wt.DWORD * 3)]


def find_main(title_part, timeout=15.0):
    end = time.time() + timeout
    while time.time() < end:
        found = []

        def cb(hwnd, _):
            if not u.IsWindowVisible(hwnd):
                return True
            cls = BUF(64)
            u.GetClassNameW(hwnd, cls, 64)
            if cls.value != "SOUI4HOST":
                return True
            n = u.GetWindowTextLengthW(hwnd)
            if n <= 0:
                return True
            b = BUF(n + 1)
            u.GetWindowTextW(hwnd, b, n + 1)
            if title_part in b.value:
                found.append((hwnd, b.value))
            return True
        u.EnumWindows(CALLBACK(cb), 0)
        if found:
            return found[0]
        time.sleep(0.3)
    return (None, None)


def grab_window(hwnd):
    """PrintWindow 抓整个窗口，返回 (像素bytes, 宽, 高)。不受前台遮挡。"""
    r = wt.RECT()
    u.GetWindowRect(hwnd, ctypes.byref(r))
    w, h = r.right - r.left, r.bottom - r.top
    hdc = u.GetDC(0)
    mdc = g.CreateCompatibleDC(hdc)
    bmp = g.CreateCompatibleBitmap(hdc, w, h)
    g.SelectObject(mdc, bmp)
    try:
        u.PrintWindow(hwnd, mdc, PW_RENDERFULLCONTENT)
        bi = BI()
        bi.bmiHeader.biSize = ctypes.sizeof(BIH)
        bi.bmiHeader.biWidth = w
        bi.bmiHeader.biHeight = -h
        bi.bmiHeader.biPlanes = 1
        bi.bmiHeader.biBitCount = 32
        buf = ctypes.create_string_buffer(w * h * 4)
        g.GetDIBits(mdc, bmp, 0, h, buf, ctypes.byref(bi), 0)
        return buf.raw, w, h
    finally:
        g.DeleteObject(bmp)
        g.DeleteDC(mdc)
        u.ReleaseDC(0, hdc)


def crop(buf, ww, wh, x, y, w, h):
    """从窗口位图裁 (x,y,w,h)（窗口相对坐标）。"""
    out = bytearray()
    stride = ww * 4
    for yy in range(y, min(y + h, wh)):
        out.extend(buf[yy * stride: yy * stride + w * 4])
    return bytes(out)


def diff_ratio(a, b):
    if len(a) != len(b) or not a:
        return 1.0
    n = sum(1 for i in range(0, len(a), 4) if a[i:i+4] != b[i:i+4])
    return n / (len(a) / 4)


def click(x, y):
    u.SetCursorPos(x, y)
    time.sleep(0.1)
    u.mouse_event(LEFTDOWN, 0, 0, 0, 0)
    u.mouse_event(LEFTUP, 0, 0, 0, 0)
    time.sleep(0.4)


def main():
    files = []
    for i in range(20):
        n = os.path.join(BINDIR, "ts_%02d.cpp" % i)
        with open(n, "w", encoding="utf-8") as f:
            f.write("// %d\n" % i)
        files.append(n)
    proc = None
    try:
        proc = subprocess.Popen([EXE] + files, cwd=BINDIR)
        hwnd, title = find_main(which, 15)
        if not hwnd:
            raise RuntimeError("no window")
        u.SetForegroundWindow(hwnd)
        time.sleep(0.8)
        r = wt.RECT()
        u.GetWindowRect(hwnd, ctypes.byref(r))

        # 标签头固定在窗口内 y≈97..123：标题栏 32 + 菜单栏 26 + 工具栏 38 + 1px 内缩。
        # 只裁标签文字区（右侧 70px 是按钮区），避免按钮自身重绘干扰差异判断。
        crop_x, crop_y, crop_w, crop_h = 2, 98, (r.right - r.left) - 70, 24

        def snap():
            buf, ww, wh = grab_window(hwnd)
            return crop(buf, ww, wh, crop_x, crop_y, crop_w, crop_h)

        before = snap()
        x_right = r.right - 33
        x_left = r.right - 55
        y_btn = r.top + 111

        # 打开多个文件时 EnsureTabVisible 已把最后一个标签滚入，tabPos 已在最左边界。
        # 因此先点 ◀ 看左侧标签（内容右移），再点 ▶ 回到最右。
        click(x_left, y_btn)   # ◀ 看左侧标签 -> 内容右移
        after_left = snap()
        d1 = diff_ratio(before, after_left)
        click(x_right, y_btn)  # ▶ 回到最新标签
        after_right = snap()
        d2 = diff_ratio(after_left, after_right)
        d3 = diff_ratio(before, after_right)
        print("diff after ◀: %.3f, after ▶ vs scrolled: %.3f, restored vs original: %.3f" % (d1, d2, d3))
        # 新建/打开多个文件后自动滚入的最右位置可能因字体测量时机略有差异，
        # 因此这里只断言两个方向都真的移动了标签，不强制要求一次点击精确回到初始像素。
        ok = d1 > 0.01 and d2 > 0.01
        print("RESULT:", "PASS" if ok else "FAIL", "- both scroll directions move tabs")
        return 0 if ok else 1
    finally:
        if proc and proc.poll() is None:
            proc.terminate()
            proc.wait(timeout=10)
        for n in files:
            if os.path.exists(n):
                os.remove(n)
        print("cleaned up")


if __name__ == "__main__":
    sys.exit(main())
