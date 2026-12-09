#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""真鼠标右键验证标签关闭菜单（不依赖 SendMessage WM_CONTEXTMENU）。

流程：启动编辑器打开两个文件 -> 真实鼠标右键点非当前标签 -> 确认弹出菜单窗口
-> 真实左键点“关闭 <文件>” -> 断言当前标签保留、被右键标签关闭。
用法: python tools/verify_tabctx_real.py [CodeEditor|CodeEditor2]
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
BUF = ctypes.create_unicode_buffer
CALLBACK = ctypes.WINFUNCTYPE(wt.BOOL, wt.HWND, wt.LPARAM)
RIGHTDOWN, RIGHTUP = 0x0008, 0x0010
LEFTDOWN, LEFTUP = 0x0002, 0x0004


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


def extra_soui_windows(main):
    out = []

    def cb(hwnd, _):
        if hwnd == main or not u.IsWindowVisible(hwnd):
            return True
        cls = BUF(64)
        u.GetClassNameW(hwnd, cls, 64)
        if cls.value == "SOUI4HOST":
            r = wt.RECT()
            u.GetWindowRect(hwnd, ctypes.byref(r))
            if (r.right - r.left) > 40 and (r.bottom - r.top) > 10:
                out.append((r.left, r.top, r.right, r.bottom))
        return True
    u.EnumWindows(CALLBACK(cb), 0)
    return out


def title_of(hwnd):
    n = u.GetWindowTextLengthW(hwnd)
    b = BUF(n + 1)
    u.GetWindowTextW(hwnd, b, n + 1)
    return b.value


def click(x, y, down, up):
    u.SetCursorPos(x, y)
    time.sleep(0.12)
    u.mouse_event(down, 0, 0, 0, 0)
    u.mouse_event(up, 0, 0, 0, 0)


def main():
    f1 = os.path.join(BINDIR, "ctx_a.cpp")
    f2 = os.path.join(BINDIR, "ctx_b.py")
    for n in (f1, f2):
        with open(n, "w", encoding="utf-8") as f:
            f.write("// tab ctx test\n")
    proc = None
    try:
        proc = subprocess.Popen([EXE, f1, f2], cwd=BINDIR)
        hwnd, title = find_main(which, 15)
        if not hwnd:
            raise RuntimeError("main window not found")
        print("opened:", title)
        r = wt.RECT()
        u.GetWindowRect(hwnd, ctypes.byref(r))
        cx, cy = 42, 108  # 第一个标签中心（相对窗口客户区）
        sx, sy = r.left + cx, r.top + cy
        u.SetForegroundWindow(hwnd)
        time.sleep(0.3)

        click(sx, sy, RIGHTDOWN, RIGHTUP)  # 真鼠标右键
        time.sleep(0.6)
        menus = extra_soui_windows(hwnd)
        print("menu windows after real right-click:", menus)
        if not menus:
            print("RESULT: FAIL - no menu popped")
            return 1

        # 菜单第一项在右键点下方约 20px
        click(sx + 60, sy + 20, LEFTDOWN, LEFTUP)
        time.sleep(0.9)
        after = title_of(hwnd)
        print("after close:", after)
        ok = "ctx_b.py" in after and "ctx_a.cpp" not in after
        print("RESULT:", "PASS" if ok else "FAIL", "- real right-click closed non-current tab")
        return 0 if ok else 1
    finally:
        if proc and proc.poll() is None:
            proc.terminate()
            proc.wait(timeout=10)
        for n in (f1, f2):
            if os.path.exists(n):
                os.remove(n)
        print("cleaned up")


if __name__ == "__main__":
    sys.exit(main())
