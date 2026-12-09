#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""拖放文件打开自检（纯 ctypes，无 PIL）。

构造 DROPFILES + GlobalAlloc，用 SendMessage(WM_DROPFILES) 模拟把文件拖到主窗口，
然后验证：① 主窗口标题变成“文件名 - CodeEditor”；② 抓 BMP 看标签页。
用法: python tools/verify_dragdrop.py [CodeEditor|CodeEditor2]
"""
import ctypes
import ctypes.wintypes as wt
import os
import shutil
import struct
import subprocess
import sys
import time

args = [a for a in sys.argv[1:] if not a.startswith("--")]
which = args[0] if args else "CodeEditor"
selftest = "--selftest" in sys.argv
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE = os.path.join(ROOT, "build", "bin", which + ".exe")
INI = os.path.join(os.path.dirname(EXE), which + ".ini")
TOOLS = os.path.join(ROOT, "tools")

user32 = ctypes.windll.user32
gdi32 = ctypes.windll.gdi32
kernel32 = ctypes.windll.kernel32
user32.SetProcessDPIAware()

WM_DROPFILES = 0x0233
WM_SELFTEST_DROP = 0x8037  # WM_APP(0x8000) + 0x37，触发编辑器同进程构造 HDROP 的自检钩子
PW_RENDERFULLCONTENT = 0x00000002
SRCCOPY = 0x00CC0020
GMEM_MOVEABLE = 0x0002

BUF = ctypes.create_unicode_buffer
CALLBACK = ctypes.WINFUNCTYPE(wt.BOOL, wt.HWND, wt.LPARAM)

# 64 位下必须显式声明指针/句柄类型，否则 HGLOBAL 被截断成 32 位
kernel32.GlobalAlloc.restype = wt.HGLOBAL
kernel32.GlobalAlloc.argtypes = [wt.UINT, ctypes.c_size_t]
kernel32.GlobalLock.restype = ctypes.c_void_p
kernel32.GlobalLock.argtypes = [wt.HGLOBAL]
kernel32.GlobalUnlock.argtypes = [wt.HGLOBAL]
user32.SendMessageW.restype = ctypes.c_ssize_t
user32.SendMessageW.argtypes = [wt.HWND, wt.UINT, wt.WPARAM, wt.LPARAM]


class POINT(ctypes.Structure):
    _fields_ = [("x", wt.LONG), ("y", wt.LONG)]


class DROPFILES(ctypes.Structure):
    _fields_ = [("pFiles", wt.DWORD), ("pt", POINT), ("fNC", wt.BOOL), ("fWide", wt.BOOL)]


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


def get_title(hwnd):
    n = user32.GetWindowTextLengthW(hwnd)
    buf = BUF(n + 1)
    user32.GetWindowTextW(hwnd, buf, n + 1)
    return buf.value


def grab_bmp(hwnd, path):
    rect = wt.RECT()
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
        row = w * 4
        img_size = row * h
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


def make_hdrop(paths):
    """构造 HDROP(HGLOBAL)：DROPFILES 头 + UTF-16LE 路径表(双 NUL 结尾)。"""
    joined = "\0".join(paths) + "\0\0"
    wide = joined.encode("utf-16-le")
    head = DROPFILES()
    head.pFiles = ctypes.sizeof(DROPFILES)
    head.pt = POINT(0, 0)
    head.fNC = 0
    head.fWide = 1
    total = ctypes.sizeof(DROPFILES) + len(wide)
    hg = kernel32.GlobalAlloc(GMEM_MOVEABLE, total)
    ptr = kernel32.GlobalLock(hg)
    ctypes.memmove(ptr, ctypes.byref(head), ctypes.sizeof(DROPFILES))
    ctypes.memmove(ptr + ctypes.sizeof(DROPFILES), wide, len(wide))
    kernel32.GlobalUnlock(hg)
    return hg


def main():
    # 准备两个测试文件（放到 exe 目录，自检钩子从那里读取）
    exedir = os.path.dirname(EXE)
    f1 = os.path.join(exedir, "drop_alpha.cpp")
    f2 = os.path.join(exedir, "drop_beta.py")
    with open(f1, "w", encoding="utf-8") as f:
        f.write("int main(){return 0;}\n")
    with open(f2, "w", encoding="utf-8") as f:
        f.write("print('dropped')\n")

    backup = open(INI, "rb").read() if os.path.exists(INI) else None
    proc = None
    try:
        proc = subprocess.Popen([EXE], cwd=os.path.dirname(EXE))
        hwnd, title = find_main(which, 15)
        if not hwnd:
            raise RuntimeError("main window not found")
        print("before:", title)

        if selftest:
            # 临时自检钩子：编辑器在同进程构造 HDROP 并调用 OnDropFiles
            user32.SendMessageW(hwnd, WM_SELFTEST_DROP, 0, 0)
        else:
            # 真实 WM_DROPFILES：真机拖放走这条路径（跨进程 HGLOBAL 无效，仅供结构参考）
            hdrop = make_hdrop([f1, f2])
            user32.SendMessageW(hwnd, WM_DROPFILES, hdrop, 0)
        time.sleep(1.5)
        after = get_title(hwnd)
        print("after: ", after)

        grab_bmp(hwnd, os.path.join(TOOLS, "dragdrop_%s.bmp" % which))

        ok = "drop_alpha.cpp" in after or "drop_beta.py" in after
        print("RESULT:", "PASS" if ok else "FAIL", "- title reflects dropped file")
        return 0 if ok else 1
    finally:
        if proc and proc.poll() is None:
            proc.terminate()
            proc.wait(timeout=10)
        if backup is None:
            if os.path.exists(INI):
                os.remove(INI)
        else:
            open(INI, "wb").write(backup)
        for p in (f1, f2):
            if os.path.exists(p):
                os.remove(p)
        print("cleaned up")


if __name__ == "__main__":
    sys.exit(main())
