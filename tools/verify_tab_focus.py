#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""验证切换标签后滚轮直接生效（CodeEditor / CodeEditor2）。

流程：
  1. 生成两个 400 行测试文件并用命令行打开；
  2. 先点编辑区滚轮作为基线，确认滚轮事件本身可用；
  3. 程序化切一次标签，再用宿主鼠标消息点回第一个标签；
  4. 不点编辑区，直接滚轮，比较编辑区像素；
  5. 再用程序化切标签（列表菜单/快捷键走同一条 OnTabSelChanged）重复验证。

用法: python tools/verify_tab_focus.py [CodeEditor|CodeEditor2]
"""
import ctypes
import ctypes.wintypes as wt
import os
import struct
import subprocess
import sys
import time

which = sys.argv[1] if len(sys.argv) > 1 else "CodeEditor"
if which not in ("CodeEditor", "CodeEditor2"):
    raise SystemExit("usage: verify_tab_focus.py [CodeEditor|CodeEditor2]")

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE = os.path.abspath(os.path.join(ROOT, "build", "bin", which + ".exe"))
TMP = os.path.join(ROOT, "tools", ".focus_test")
CMD_TAB_NEXT = 1701
WM_COMMAND = 0x0111
WM_LBUTTONDOWN = 0x0201
WM_LBUTTONUP = 0x0202
WM_MOUSEWHEEL = 0x020A
PW_RENDERFULLCONTENT = 0x00000002
SRCCOPY = 0x00CC0020
MOUSEEVENTF_WHEEL = 0x0800
SWP_NOZORDER = 0x0004
SWP_SHOWWINDOW = 0x0040

u = ctypes.windll.user32
g = ctypes.windll.gdi32
try:
    u.SetProcessDPIAware()
except Exception:
    pass

ULONG_PTR = ctypes.c_uint64 if ctypes.sizeof(ctypes.c_void_p) == 8 else ctypes.c_uint32
CALLBACK = ctypes.WINFUNCTYPE(wt.BOOL, wt.HWND, wt.LPARAM)
BUF = ctypes.create_unicode_buffer

u.EnumWindows.argtypes = [CALLBACK, wt.LPARAM]
u.SendMessageW.argtypes = [wt.HWND, wt.UINT, wt.WPARAM, wt.LPARAM]
u.SendMessageW.restype = ctypes.c_ssize_t
u.SetWindowPos.argtypes = [wt.HWND, wt.HWND, ctypes.c_int, ctypes.c_int,
                           ctypes.c_int, ctypes.c_int, wt.UINT]
u.mouse_event.argtypes = [wt.DWORD, wt.DWORD, wt.DWORD, wt.DWORD, ULONG_PTR]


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


def find_main(title_part, timeout=20.0):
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
            text = BUF(n + 1)
            u.GetWindowTextW(hwnd, text, n + 1)
            if title_part in text.value:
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
        return buf.raw[:w * h * 4], w, h
    finally:
        g.DeleteObject(bmp)
        g.DeleteDC(mdc)
        u.ReleaseDC(hwnd, hdc)


def diff_score(a, b, x0=90, y0=132, x1_pad=90, y1_pad=42):
    raw_a, wa, ha = a
    raw_b, wb, hb = b
    x1 = min(wa, wb) - x1_pad
    y1 = min(ha, hb) - y1_pad
    total = count = 0
    for y in range(y0, y1, 2):
        for x in range(x0, x1, 2):
            ia = (y * wa + x) * 4
            ib = (y * wb + x) * 4
            for c in range(3):
                total += abs(raw_a[ia + c] - raw_b[ib + c])
                count += 1
    return total / max(1, count)


def make_test_files():
    os.makedirs(TMP, exist_ok=True)
    paths = []
    for name, tag in (("alpha.txt", "ALPHA"), ("beta.txt", "BETA")):
        p = os.path.join(TMP, name)
        with open(p, "w", encoding="ascii") as f:
            for i in range(1, 401):
                f.write("%s line %04d lorem ipsum dolor sit amet consectetur "
                        "adipiscing elit sed do eiusmod tempor\n" % (tag, i))
        paths.append(p)
    return paths


def click_at(hwnd, x, y):
    lp = (y << 16) | x
    u.SendMessageW(hwnd, WM_LBUTTONDOWN, 1, lp)
    time.sleep(0.05)
    u.SendMessageW(hwnd, WM_LBUTTONUP, 0, lp)


def scroll(hwnd):
    r = wt.RECT()
    u.GetWindowRect(hwnd, ctypes.byref(r))
    z = ctypes.c_int16(-360).value & 0xFFFF
    wparam = (z << 16) | 0
    u.SendMessageW(hwnd, 0x0200, 0, (320 << 16) | 320)  # WM_MOUSEMOVE
    for _ in range(3):
        u.SendMessageW(hwnd, WM_MOUSEWHEEL, wparam, (320 << 16) | 320)
        time.sleep(0.12)
    time.sleep(0.5)


def main():
    proc = None
    try:
        fa, fb = make_test_files()
        proc = subprocess.Popen([EXE, fa, fb], cwd=os.path.dirname(EXE))
        hwnd = find_main(which)
        if not hwnd:
            raise RuntimeError("main window not found")
        u.SetWindowPos(hwnd, None, 80, 80, 1100, 760, SWP_NOZORDER | SWP_SHOWWINDOW)
        u.SetForegroundWindow(hwnd)
        time.sleep(2.0)

        # 基线：点编辑区后滚轮，确认滚轮事件本身能滚内容。
        click_at(hwnd, 320, 320)
        time.sleep(0.5)
        before_base = grab(hwnd)
        scroll(hwnd)
        d_base = diff_score(before_base, grab(hwnd))

        # 切到第 2 个标签，再点回第 1 个标签；点完不点编辑区，直接滚轮。
        u.SendMessageW(hwnd, WM_COMMAND, CMD_TAB_NEXT, 0)
        time.sleep(0.5)
        click_at(hwnd, 60, 110)  # 第一个标签头（宿主客户区坐标）
        time.sleep(0.6)
        before_click = grab(hwnd)
        scroll(hwnd)
        d_click = diff_score(before_click, grab(hwnd))

        # 程序化切标签（列表菜单/快捷键走同一条 OnTabSelChanged）。
        u.SendMessageW(hwnd, WM_COMMAND, CMD_TAB_NEXT, 0)
        time.sleep(0.6)
        before_cmd = grab(hwnd)
        scroll(hwnd)
        d_cmd = diff_score(before_cmd, grab(hwnd))

        print("%s wheel diff: baseline=%.3f  after tab click=%.3f  "
              "after cmd switch=%.3f" % (which, d_base, d_click, d_cmd))
        if d_base < 0.2 or d_click < 0.2 or d_cmd < 0.2:
            print("RESULT: FAIL - wheel did not scroll the editor after tab switch")
            return 1
        print("RESULT: PASS - wheel scrolls immediately after tab switch")
        return 0
    finally:
        if proc and proc.poll() is None:
            proc.terminate()
            try:
                proc.wait(timeout=10)
            except Exception:
                proc.kill()


if __name__ == "__main__":
    sys.exit(main())
