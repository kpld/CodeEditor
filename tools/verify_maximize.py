#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""最大化状态栏遮挡自检（纯 ctypes，无 PIL）。

启动编辑器 -> 发 SC_MAXIMIZE（走 OnSysCommand 手动最大化到工作区）
-> 检查窗口矩形是否等于显示器工作区（原生最大化会是“工作区 ± frame”，底部压到任务栏）
-> 抓 BMP -> 发 SC_RESTORE 验证还原。
用法: python tools/verify_maximize.py [CodeEditor|CodeEditor2]
"""
import ctypes
import ctypes.wintypes as wt
import os
import struct
import subprocess
import sys
import time

which = sys.argv[1] if len(sys.argv) > 1 else "CodeEditor"
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE = os.path.join(ROOT, "build", "bin", which + ".exe")
TOOLS = os.path.join(ROOT, "tools")

user32 = ctypes.windll.user32
gdi32 = ctypes.windll.gdi32
user32.SetProcessDPIAware()

WM_SYSCOMMAND = 0x0112
SC_MAXIMIZE = 0xF030
SC_RESTORE = 0xF120
MONITOR_DEFAULTTONEAREST = 0x0002
PW_RENDERFULLCONTENT = 0x00000002
SRCCOPY = 0x00CC0020

BUF = ctypes.create_unicode_buffer
CALLBACK = ctypes.WINFUNCTYPE(wt.BOOL, wt.HWND, wt.LPARAM)


class RECT(ctypes.Structure):
    _fields_ = [("left", wt.LONG), ("top", wt.LONG), ("right", wt.LONG), ("bottom", wt.LONG)]


class MONITORINFO(ctypes.Structure):
    _fields_ = [("cbSize", wt.DWORD), ("rcMonitor", RECT), ("rcWork", RECT), ("dwFlags", wt.DWORD)]


class BITMAPINFOHEADER(ctypes.Structure):
    _fields_ = [
        ("biSize", wt.DWORD), ("biWidth", wt.LONG), ("biHeight", wt.LONG),
        ("biPlanes", wt.WORD), ("biBitCount", wt.WORD), ("biCompression", wt.DWORD),
        ("biSizeImage", wt.DWORD), ("biXPelsPerMeter", wt.LONG),
        ("biYPelsPerMeter", wt.LONG), ("biClrUsed", wt.DWORD), ("biClrImportant", wt.DWORD),
    ]


class BITMAPINFO(ctypes.Structure):
    _fields_ = [("bmiHeader", BITMAPINFOHEADER), ("bmiColors", wt.DWORD * 3)]


def find_main(title_part, timeout=15.0):
    end = time.time() + timeout
    while time.time() < end:
        found = []

        def cb(hwnd, _):
            if not user32.IsWindowVisible(hwnd):
                return True
            cls = BUF(64)
            user32.GetClassNameW(hwnd, cls, 64)
            if cls.value != "SOUI4HOST":
                return True
            n = user32.GetWindowTextLengthW(hwnd)
            if n <= 0:
                return True
            buf = BUF(n + 1)
            user32.GetWindowTextW(hwnd, buf, n + 1)
            if title_part in buf.value:
                found.append((hwnd, buf.value))
            return True

        user32.EnumWindows(CALLBACK(cb), 0)
        if found:
            return found[0]
        time.sleep(0.3)
    return (None, None)


def get_rect(hwnd):
    r = RECT()
    user32.GetWindowRect(hwnd, ctypes.byref(r))
    return (r.left, r.top, r.right, r.bottom)


def get_workarea(hwnd):
    hmon = user32.MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST)
    mi = MONITORINFO()
    mi.cbSize = ctypes.sizeof(MONITORINFO)
    if not user32.GetMonitorInfoW(hmon, ctypes.byref(mi)):
        return None
    r = mi.rcWork
    return (r.left, r.top, r.right, r.bottom)


def grab_bmp(hwnd, path):
    rect = RECT()
    user32.GetWindowRect(hwnd, ctypes.byref(rect))
    w, h = rect.right - rect.left, rect.bottom - rect.top
    hdc = user32.GetWindowDC(hwnd)
    mdc = gdi32.CreateCompatibleDC(hdc)
    bmp = gdi32.CreateCompatibleBitmap(hdc, w, h)
    gdi32.SelectObject(mdc, bmp)
    try:
        if not user32.PrintWindow(hwnd, mdc, PW_RENDERFULLCONTENT):
            gdi32.BitBlt(mdc, 0, 0, w, h, hdc, 0, 0, SRCCOPY)
        bi = BITMAPINFO()
        bi.bmiHeader.biSize = ctypes.sizeof(BITMAPINFOHEADER)
        bi.bmiHeader.biWidth = w
        bi.bmiHeader.biHeight = -h
        bi.bmiHeader.biPlanes = 1
        bi.bmiHeader.biBitCount = 32
        bi.bmiHeader.biCompression = 0
        buf = ctypes.create_string_buffer(w * h * 4)
        gdi32.GetDIBits(mdc, bmp, 0, h, buf, ctypes.byref(bi), 0)
        img_size = w * 4 * h
        fh = struct.pack("<2sIHHI", b"BM", 14 + 40 + img_size, 0, 0, 54)
        ih = struct.pack("<IiiHHIIiiII", 40, w, -h, 1, 32, 0, img_size, 0, 0, 0, 0)
        with open(path, "wb") as f:
            f.write(fh)
            f.write(ih)
            f.write(buf.raw)
        print("saved", path, "(%dx%d)" % (w, h))
    finally:
        gdi32.DeleteObject(bmp)
        gdi32.DeleteDC(mdc)
        user32.ReleaseDC(hwnd, hdc)


def main():
    proc = None
    try:
        proc = subprocess.Popen([EXE], cwd=os.path.dirname(EXE))
        hwnd, title = find_main(which, 15)
        if not hwnd:
            raise RuntimeError("main window not found")

        rc0 = get_rect(hwnd)
        work = get_workarea(hwnd)
        print("initial rect:", rc0)
        print("work area   :", work)

        # 触发最大化（走 OnSysCommand 拦截 -> OnMaximize -> MaximizeToWorkArea）
        user32.SendMessageW(hwnd, WM_SYSCOMMAND, SC_MAXIMIZE, 0)
        time.sleep(1.2)
        rc1 = get_rect(hwnd)
        print("maximized   :", rc1)

        grab_bmp(hwnd, os.path.join(TOOLS, "maximize_%s.bmp" % which))

        # 还原验证
        user32.SendMessageW(hwnd, WM_SYSCOMMAND, SC_RESTORE, 0)
        time.sleep(1.0)
        rc2 = get_rect(hwnd)
        print("restored    :", rc2)

        if work is None:
            print("RESULT: FAIL - no work area")
            return 1
        # 最大化后底边应正好落在工作区底边（±2px 容差）；原生最大化会超出到屏幕底
        bottom_ok = abs(rc1[3] - work[3]) <= 2
        full_ok = (abs(rc1[0] - work[0]) <= 2 and abs(rc1[1] - work[1]) <= 2
                   and abs(rc1[2] - work[2]) <= 2 and bottom_ok)
        restore_ok = (abs(rc2[0] - rc0[0]) <= 2 and abs(rc2[1] - rc0[1]) <= 2
                      and abs(rc2[2] - rc0[2]) <= 2 and abs(rc2[3] - rc0[3]) <= 2)
        print("  bottom within work area:", bottom_ok, "(%d vs %d)" % (rc1[3], work[3]))
        print("  full rect == work area :", full_ok)
        print("  restored to original   :", restore_ok)
        ok = full_ok and restore_ok
        print("RESULT:", "PASS" if ok else "FAIL")
        return 0 if ok else 1
    finally:
        if proc and proc.poll() is None:
            proc.terminate()
            proc.wait(timeout=10)


if __name__ == "__main__":
    sys.exit(main())
