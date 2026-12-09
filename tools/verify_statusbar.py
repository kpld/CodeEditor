#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""验证“视图 -> 显示状态栏”开关。

启动编辑器 -> 抓初始窗口 -> 发 CMD_VIEW_STATUSBAR -> 抓隐藏后的窗口
-> 比较底部状态栏条带 -> 再发一次命令恢复显示并复查。

用法: python tools/verify_statusbar.py [CodeEditor|CodeEditor2]
"""
import ctypes
import ctypes.wintypes as wt
import os
import subprocess
import sys
import time

which = sys.argv[1] if len(sys.argv) > 1 else "CodeEditor"
if which not in ("CodeEditor", "CodeEditor2"):
    raise SystemExit("usage: verify_statusbar.py [CodeEditor|CodeEditor2]")

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE = os.path.abspath(os.path.join(ROOT, "build", "bin", which + ".exe"))
CMD_VIEW_STATUSBAR = 1319

u = ctypes.windll.user32
g = ctypes.windll.gdi32
PW_RENDERFULLCONTENT = 0x00000002
SRCCOPY = 0x00CC0020
WM_COMMAND = 0x0111
BUF = ctypes.create_unicode_buffer
CALLBACK = ctypes.WINFUNCTYPE(wt.BOOL, wt.HWND, wt.LPARAM)


class BITMAPINFOHEADER(ctypes.Structure):
    _fields_ = [
        ("biSize", wt.DWORD), ("biWidth", wt.LONG), ("biHeight", wt.LONG),
        ("biPlanes", wt.WORD), ("biBitCount", wt.WORD), ("biCompression", wt.DWORD),
        ("biSizeImage", wt.DWORD), ("biXPelsPerMeter", wt.LONG),
        ("biYPelsPerMeter", wt.LONG), ("biClrUsed", wt.DWORD),
        ("biClrImportant", wt.DWORD),
    ]


class BITMAPINFO(ctypes.Structure):
    _fields_ = [("bmiHeader", BITMAPINFOHEADER), ("bmiColors", wt.DWORD * 3)]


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
                found.append(hwnd)
            return True

        u.EnumWindows(CALLBACK(cb), 0)
        if found:
            return found[0]
        time.sleep(0.3)
    return None


def grab(hwnd):
    r = wt.RECT()
    u.GetWindowRect(hwnd, ctypes.byref(r))
    w, h = r.right - r.left, r.bottom - r.top
    hdc = u.GetWindowDC(hwnd)
    mdc = g.CreateCompatibleDC(hdc)
    bmp = g.CreateCompatibleBitmap(hdc, w, h)
    g.SelectObject(mdc, bmp)
    try:
        if not u.PrintWindow(hwnd, mdc, PW_RENDERFULLCONTENT):
            g.BitBlt(mdc, 0, 0, w, h, hdc, 0, 0, SRCCOPY)
        bi = BITMAPINFO()
        bi.bmiHeader.biSize = ctypes.sizeof(BITMAPINFOHEADER)
        bi.bmiHeader.biWidth = w
        bi.bmiHeader.biHeight = -h
        bi.bmiHeader.biPlanes = 1
        bi.bmiHeader.biBitCount = 32
        bi.bmiHeader.biCompression = 0
        buf = ctypes.create_string_buffer(w * h * 4)
        g.GetDIBits(mdc, bmp, 0, h, buf, ctypes.byref(bi), 0)
        return (buf.raw[:w * h * 4], w, h)
    finally:
        g.DeleteObject(bmp)
        g.DeleteDC(mdc)
        u.ReleaseDC(hwnd, hdc)


def bottom_band_stats(a, y0_offset=34, y1_offset=5):
    """底部状态栏条带的平均 RGB 与像素数。"""
    raw, w, h = a
    y0 = max(0, h - y0_offset)
    y1 = max(y0 + 1, h - y1_offset)
    x0, x1 = 20, max(21, w - 80)
    total = [0, 0, 0]
    count = 0
    for y in range(y0, y1):
        base = (y * w + x0) * 4
        for x in range(x0, x1):
            i = base + (x - x0) * 4
            for c in range(3):  # BGRA，忽略 alpha
                total[c] += raw[i + c]
            count += 1
    return ([round(v / max(1, count), 2) for v in total], count)


def band_score(a, b, y0_offset=34, y1_offset=5):
    """两张图底部条带的平均 RGB 字节差。"""
    raw_a, wa, ha = a
    raw_b, wb, hb = b
    y0a = max(0, ha - y0_offset)
    y0b = max(0, hb - y0_offset)
    y1a = max(y0a + 1, ha - y1_offset)
    y1b = max(y0b + 1, hb - y1_offset)
    x0, x1 = 20, min(wa, wb) - 80
    total = count = 0
    for dy in range(min(y1a - y0a, y1b - y0b)):
        base_a = ((y0a + dy) * wa + x0) * 4
        base_b = ((y0b + dy) * wb + x0) * 4
        for x in range(x0, x1):
            ia = base_a + (x - x0) * 4
            ib = base_b + (x - x0) * 4
            for c in range(3):
                total += abs(raw_a[ia + c] - raw_b[ib + c])
                count += 1
    return total / max(1, count)


def main():
    proc = None
    try:
        proc = subprocess.Popen([EXE], cwd=os.path.dirname(EXE))
        hwnd = find_main(which)
        if not hwnd:
            raise RuntimeError("main window not found")
        u.SetForegroundWindow(hwnd)
        time.sleep(1.2)

        before = grab(hwnd)
        u.SendMessageW(hwnd, WM_COMMAND, CMD_VIEW_STATUSBAR, 0)
        time.sleep(0.7)
        hidden = grab(hwnd)
        d_hide = band_score(before, hidden)

        u.SendMessageW(hwnd, WM_COMMAND, CMD_VIEW_STATUSBAR, 0)
        time.sleep(0.7)
        restored = grab(hwnd)
        d_restore = band_score(before, restored)

        avg_before, _ = bottom_band_stats(before)
        avg_hidden, _ = bottom_band_stats(hidden)
        avg_restored, _ = bottom_band_stats(restored)
        delta = sum(abs(avg_before[i] - avg_hidden[i]) for i in range(3)) / 3

        print("status band diff: hidden=%.3f restored=%.3f" % (d_hide, d_restore))
        print("bottom avg RGB: before=%s hidden=%s restored=%s" %
              (avg_before, avg_hidden, avg_restored))
        print("bottom avg delta=%.2f" % delta)

        if d_hide < 0.5:
            print("RESULT: FAIL - status bar did not visibly hide")
            return 1
        if delta < 1.0:
            print("RESULT: FAIL - bottom band color did not change (blank band may remain)")
            return 1
        if d_restore > 0.5:
            print("RESULT: FAIL - status bar did not visibly return")
            return 1
        print("RESULT: PASS - view status bar toggle works")
        return 0
    finally:
        if proc and proc.poll() is None:
            proc.terminate()
            proc.wait(timeout=10)


if __name__ == "__main__":
    sys.exit(main())
