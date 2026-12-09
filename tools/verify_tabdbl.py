#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""真鼠标双击标签栏空白区 -> 新建文档验证。
流程：启动编辑器打开一个文件 -> 找到标签栏空白区（最后一个标签右侧、标签头内）
-> 真鼠标双击 -> 断言标签数量增加（出现“新建 N”标签）。
用法: python tools/verify_tabdbl.py [CodeEditor|CodeEditor2]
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


def title_of(hwnd):
    n = u.GetWindowTextLengthW(hwnd)
    b = BUF(n + 1)
    u.GetWindowTextW(hwnd, b, n + 1)
    return b.value


def dblclick(x, y):
    u.SetCursorPos(x, y)
    time.sleep(0.1)
    for _ in range(2):
        u.mouse_event(LEFTDOWN, 0, 0, 0, 0)
        u.mouse_event(LEFTUP, 0, 0, 0, 0)
        time.sleep(0.06)


def main():
    f1 = os.path.join(BINDIR, "dbl_test.cpp")
    with open(f1, "w", encoding="utf-8") as f:
        f.write("// double click test\n")
    proc = None
    try:
        proc = subprocess.Popen([EXE, f1], cwd=BINDIR)
        hwnd, title = find_main(which, 15)
        if not hwnd:
            raise RuntimeError("main window not found")
        print("opened:", title)
        r = wt.RECT()
        u.GetWindowRect(hwnd, ctypes.byref(r))
        u.SetForegroundWindow(hwnd)
        time.sleep(0.3)

        # 标签栏 y≈108（相对窗口）。标签头高度约 26px。
        # 已打开一个标签“dbl_test.cpp”，宽度约 100+px；空白区取 x≈700（远离标签）。
        # 依次试几个 x 位置，找到能触发新建的点。
        for cx in (700, 500, 350, 250, 900):
            sx, sy = r.left + cx, r.top + 108
            before = title_of(hwnd)
            dblclick(sx, sy)
            time.sleep(0.6)
            after = title_of(hwnd)
            print("dblclick at", cx, "->", after)
            if after != before and ("新建" in after or "New" in after):
                print("RESULT: PASS - blank tab area double-click created new document")
                return 0
        print("RESULT: FAIL - no new document created")
        return 1
    finally:
        if proc and proc.poll() is None:
            proc.terminate()
            proc.wait(timeout=10)
        if os.path.exists(f1):
            os.remove(f1)
        print("cleaned up")


if __name__ == "__main__":
    sys.exit(main())
