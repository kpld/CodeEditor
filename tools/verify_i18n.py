#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""中英文切换自检：启动 -> 截图 -> 发送 WM_COMMAND 切语言 -> 重启验证持久化。"""
import os
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import capture  # noqa: E402

WM_COMMAND = 0x0111
CMD_ZH = 1316
CMD_EN = 1317
INI = os.path.join(os.path.dirname(capture.EXE), "CodeEditor.ini")


def find():
    hwnd, title = capture.find_window("CodeEditor", 15)
    return hwnd


def snap(path):
    hwnd = find()
    if not hwnd:
        raise RuntimeError("window not found")
    capture.user32.ShowWindow(hwnd, 9)
    capture.user32.SetForegroundWindow(hwnd)
    time.sleep(1.0)
    img = capture.grab(hwnd, "printwindow")
    img.save(path)
    print("saved", path)


def switch(cmd):
    hwnd = find()
    if not hwnd:
        raise RuntimeError("window not found")
    capture.user32.PostMessageW(hwnd, WM_COMMAND, cmd, 0)
    time.sleep(1.5)


def lang_from_ini():
    if not os.path.exists(INI):
        return "missing"
    raw = open(INI, "rb").read()
    for enc in ("utf-16", "utf-8", "latin-1"):
        try:
            text = raw.decode(enc)
            break
        except Exception:
            continue
    for line in text.splitlines():
        if "Language" in line:
            return line.strip()
    return "no Language key"


def main():
    backup = open(INI, "rb").read() if os.path.exists(INI) else None
    proc = None
    try:
        proc = subprocess.Popen([capture.EXE], cwd=os.path.dirname(capture.EXE))
        snap("tools/i18n_zh.png")
        switch(CMD_EN)
        snap("tools/i18n_en.png")
        print("ini after EN:", lang_from_ini())
        proc.terminate()
        proc.wait(timeout=10)
        proc = None

        # 重启验证持久化
        proc = subprocess.Popen([capture.EXE], cwd=os.path.dirname(capture.EXE))
        snap("tools/i18n_en_restart.png")
        switch(CMD_ZH)
        snap("tools/i18n_zh_restore.png")
        print("ini after ZH:", lang_from_ini())
    finally:
        if proc and proc.poll() is None:
            proc.terminate()
            proc.wait(timeout=10)
        if backup is None:
            if os.path.exists(INI):
                os.remove(INI)
        else:
            open(INI, "wb").write(backup)
        print("ini restored")


if __name__ == "__main__":
    main()
