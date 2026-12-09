#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
窗口截图工具（自检用）。

优先 PrintWindow(PW_RENDERFULLCONTENT)，失败则退回 BitBlt 窗口 DC。
这样在无法做屏幕抓取的环境（远程/沙箱会话）里也能拿到窗口内容。

用法：
  python tools/capture.py <输出png> [标题片段]
  python tools/capture.py <输出png> --launch [要打开的文件 ...]
"""

import ctypes
import ctypes.wintypes as wt
import os
import subprocess
import sys
import time

from PIL import Image

user32 = ctypes.windll.user32
gdi32 = ctypes.windll.gdi32
user32.SetProcessDPIAware()

EXE = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "build", "bin",
                   "CodeEditor.exe")

PW_RENDERFULLCONTENT = 0x00000002
SRCCOPY = 0x00CC0020


def find_window(title_part, timeout=20.0):
    end = time.time() + timeout
    while time.time() < end:
        found = []

        @ctypes.WINFUNCTYPE(wt.BOOL, wt.HWND, wt.LPARAM)
        def cb(hwnd, _):
            if not user32.IsWindowVisible(hwnd):
                return True
            n = user32.GetWindowTextLengthW(hwnd)
            if n <= 0:
                return True
            buf = ctypes.create_unicode_buffer(n + 1)
            user32.GetWindowTextW(hwnd, buf, n + 1)
            # 只看编辑器主窗口：资源管理器窗口标题里可能含 "CodeEditor2" 路径，
            # 单靠标题子串会抓错窗口（曾导致所有语言截到同一张图）。
            cls = ctypes.create_unicode_buffer(64)
            user32.GetClassNameW(hwnd, cls, 64)
            if cls.value != "SOUI4HOST":
                return True
            if title_part in buf.value:
                found.append((hwnd, buf.value))
            return True

        user32.EnumWindows(cb, 0)
        if found:
            return found[0]
        time.sleep(0.3)
    return (None, None)


class BITMAPINFOHEADER(ctypes.Structure):
    _fields_ = [
        ("biSize", wt.DWORD),
        ("biWidth", wt.LONG),
        ("biHeight", wt.LONG),
        ("biPlanes", wt.WORD),
        ("biBitCount", wt.WORD),
        ("biCompression", wt.DWORD),
        ("biSizeImage", wt.DWORD),
        ("biXPelsPerMeter", wt.LONG),
        ("biYPelsPerMeter", wt.LONG),
        ("biClrUsed", wt.DWORD),
        ("biClrImportant", wt.DWORD),
    ]


class BITMAPINFO(ctypes.Structure):
    _fields_ = [("bmiHeader", BITMAPINFOHEADER), ("bmiColors", wt.DWORD * 3)]


def grab(hwnd, method):
    rect = wt.RECT()
    user32.GetWindowRect(hwnd, ctypes.byref(rect))
    w = rect.right - rect.left
    h = rect.bottom - rect.top
    if w <= 0 or h <= 0:
        raise RuntimeError("bad window rect")

    hdc = user32.GetWindowDC(hwnd)
    mdc = gdi32.CreateCompatibleDC(hdc)
    bmp = gdi32.CreateCompatibleBitmap(hdc, w, h)
    gdi32.SelectObject(mdc, bmp)
    try:
        if method == "printwindow":
            ok = user32.PrintWindow(hwnd, mdc, PW_RENDERFULLCONTENT)
            if not ok:
                gdi32.BitBlt(mdc, 0, 0, w, h, hdc, 0, 0, SRCCOPY)
        else:
            gdi32.BitBlt(mdc, 0, 0, w, h, hdc, 0, 0, SRCCOPY)

        bi = BITMAPINFO()
        bi.bmiHeader.biSize = ctypes.sizeof(BITMAPINFOHEADER)
        bi.bmiHeader.biWidth = w
        bi.bmiHeader.biHeight = -h  # top-down
        bi.bmiHeader.biPlanes = 1
        bi.bmiHeader.biBitCount = 32
        bi.bmiHeader.biCompression = 0  # BI_RGB

        buf = ctypes.create_string_buffer(w * h * 4)
        gdi32.GetDIBits(mdc, bmp, 0, h, buf, ctypes.byref(bi), 0)
        img = Image.frombuffer("RGBA", (w, h), buf, "raw", "BGRA", 0, 1).convert("RGB")
        return img
    finally:
        gdi32.DeleteObject(bmp)
        gdi32.DeleteDC(mdc)
        user32.ReleaseDC(hwnd, hdc)


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        return 1
    out = sys.argv[1]
    args = sys.argv[2:]
    launch = "--launch" in args
    if launch:
        args.remove("--launch")
    files = [a for a in args if not a.startswith("--")]
    title = "CodeEditor"

    if launch:
        subprocess.Popen([EXE] + files, cwd=os.path.dirname(EXE))
        time.sleep(1.0)

    hwnd, wtitle = find_window(title)
    if not hwnd:
        print("window not found")
        return 2

    user32.ShowWindow(hwnd, 9)
    user32.SetForegroundWindow(hwnd)
    time.sleep(1.5)

    img = grab(hwnd, "printwindow")
    img.save(out)
    print("saved %s (%dx%d) title=%s" % (out, img.width, img.height, wtitle))
    return 0


if __name__ == "__main__":
    sys.exit(main())
