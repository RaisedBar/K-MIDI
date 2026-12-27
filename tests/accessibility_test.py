"""Runs the real K-MIDI.exe and checks its accessibility the way a screen reader sees it (Windows UI Automation).

    python tests/accessibility_test.py <K-MIDI.exe> <templates folder>

Needs Windows, Python 3.8 or later and comtypes (python -m pip install comtypes). Each group of checks runs its own copy
of the program on its own hidden desktop, so nothing appears on the screen, takes the focus or makes a screen reader speak.
It can't tell what a screen reader says: only that names, values, focus and messages are there for it to read.

    python tests/accessibility_test.py --real-keys <K-MIDI.exe> <templates folder>

This checks F1 and Escape in the main window and the dialogs instead, which need keys from a real keyboard. It opens
windows on the desktop and types into them, so it only runs on a build machine (where the environment variable CI is set).
"""
import sys

sys.coinit_flags = 0  # multithreaded COM: makes no hidden windows, which would stop a thread changing desktop

import concurrent.futures
import ctypes
import itertools
import os
import re
import threading
import time
import traceback
from ctypes import wintypes as w

import comtypes
import comtypes.client

comtypes.client.GetModule("UIAutomationCore.dll")
from comtypes.gen import UIAutomationClient as UIA  # noqa: E402

user32 = ctypes.WinDLL("user32", use_last_error=True)
kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)
ENUM = ctypes.WINFUNCTYPE(w.BOOL, w.HWND, w.LPARAM)
user32.CreateDesktopW.restype = w.HANDLE
user32.CreateDesktopW.argtypes = [w.LPCWSTR, w.LPCWSTR, ctypes.c_void_p, w.DWORD, w.DWORD, ctypes.c_void_p]
user32.SetThreadDesktop.argtypes = user32.CloseDesktop.argtypes = [w.HANDLE]
user32.GetThreadDesktop.restype = w.HANDLE
user32.EnumDesktopWindows.argtypes = [w.HANDLE, ENUM, w.LPARAM]
user32.EnumChildWindows.argtypes = [w.HWND, ENUM, w.LPARAM]
user32.PostMessageW.argtypes = [w.HWND, w.UINT, w.WPARAM, w.LPARAM]
user32.SendMessageTimeoutW.argtypes = [w.HWND, w.UINT, w.WPARAM, w.LPARAM, w.UINT, w.UINT, ctypes.c_void_p]
user32.GetMenu.restype = user32.GetSubMenu.restype = w.HMENU
user32.GetMenu.argtypes = [w.HWND]
user32.GetSubMenu.argtypes = [w.HMENU, ctypes.c_int]
user32.GetMenuItemCount.argtypes = [w.HMENU]
user32.GetMenuItemID.argtypes = [w.HMENU, ctypes.c_int]
user32.GetMenuItemID.restype = ctypes.c_uint
user32.GetMenuStringW.argtypes = [w.HMENU, w.UINT, w.LPWSTR, ctypes.c_int, w.UINT]
user32.GetWindowLongW.argtypes = [w.HWND, ctypes.c_int]
kernel32.TerminateProcess.argtypes = [w.HANDLE, w.UINT]
kernel32.WaitForSingleObject.argtypes = [w.HANDLE, w.DWORD]
kernel32.CloseHandle.argtypes = [w.HANDLE]

SHIFT, CTRL, ALT = 0x10, 0x11, 0x12
TAB, ENTER, ESCAPE, END, HOME, RIGHT, DOWN, F1 = 0x09, 0x0D, 0x1B, 0x23, 0x24, 0x27, 0x28, 0x70
WS_VISIBLE, WS_DISABLED, WS_TABSTOP = 0x10000000, 0x08000000, 0x00010000
REAL_KEYS = False  # set by --real-keys
WAIT = 15.0  # seconds before giving up on something that should happen
PAGE_WAIT = 60.0  # the same for a help page: the web view can be slow to start the first time on a new computer


class StartupInfo(ctypes.Structure):
    _fields_ = [("cb", w.DWORD), ("reserved", w.LPWSTR), ("desktop", w.LPWSTR), ("title", w.LPWSTR),
                ("x", w.DWORD), ("y", w.DWORD), ("xs", w.DWORD), ("ys", w.DWORD), ("xc", w.DWORD), ("yc", w.DWORD),
                ("fill", w.DWORD), ("flags", w.DWORD), ("show", w.WORD), ("cbr2", w.WORD), ("r2", ctypes.c_void_p),
                ("i", w.HANDLE), ("o", w.HANDLE), ("e", w.HANDLE)]


class ProcessInfo(ctypes.Structure):
    _fields_ = [("process", w.HANDLE), ("thread", w.HANDLE), ("pid", w.DWORD), ("tid", w.DWORD)]


class GuiInfo(ctypes.Structure):
    _fields_ = [("cb", w.DWORD), ("flags", w.DWORD), ("active", w.HWND), ("focus", w.HWND), ("capture", w.HWND),
                ("menu", w.HWND), ("move", w.HWND), ("caret", w.HWND), ("rc", w.RECT)]


class KeyInput(ctypes.Structure):
    _fields_ = [("vk", w.WORD), ("scan", w.WORD), ("flags", w.DWORD), ("time", w.DWORD), ("extra", ctypes.c_size_t)]


class Input(ctypes.Structure):
    # The padding makes it the size of Windows' INPUT, whose largest member is the mouse's
    _fields_ = [("kind", w.DWORD), ("key", KeyInput), ("padding", ctypes.c_ubyte * 8)]


def type_keys(*keys):
    """Presses the keys in order, then releases them in reverse, as on a real keyboard."""
    events = [(k, 0) for k in keys] + [(k, 2) for k in reversed(keys)]
    inputs = (Input * len(events))()
    for event, (vk, flags) in zip(inputs, events):
        extended = 1 if vk in (END, HOME, RIGHT, DOWN) else 0
        event.kind, event.key = 1, KeyInput(vk, user32.MapVirtualKeyW(vk, 0), flags | extended, 0, 0)
    if user32.SendInput(len(events), inputs, ctypes.sizeof(Input)) != len(events):
        raise ctypes.WinError(ctypes.get_last_error())


class Report:
    """The checks of one group, printed together at the end so groups running at once don't mix."""

    def __init__(self, name):
        self.name, self.lines, self.checks, self.failures = name, [], 0, 0

    def check(self, ok, what):
        self.checks += 1
        if not ok:
            self.failures += 1
            self.lines.append("FAILED: " + what)
        return ok

    def note(self, text):
        self.lines.append(text)


def text_of(hwnd):
    buffer = ctypes.create_unicode_buffer(1024)
    copied = ctypes.c_size_t()
    user32.SendMessageTimeoutW(hwnd, 0x000D, 1024, ctypes.cast(buffer, ctypes.c_void_p).value, 2, 3000,
                               ctypes.byref(copied))  # WM_GETTEXT
    return buffer.value


def class_of(hwnd):
    buffer = ctypes.create_unicode_buffer(256)
    user32.GetClassNameW(w.HWND(hwnd), buffer, 256)
    return buffer.value


class App:
    """One copy of the program on a hidden desktop of its own."""

    _numbers = itertools.count()

    def __init__(self, exe, *files):
        name = self.desktop = None
        if not REAL_KEYS:
            name = "KMidiTest%d_%d" % (os.getpid(), next(self._numbers))
            self.old_desktop = user32.GetThreadDesktop(kernel32.GetCurrentThreadId())
            self.desktop = user32.CreateDesktopW(name, None, None, 0, 0x10000000, None)
            if not self.desktop or not user32.SetThreadDesktop(self.desktop):
                raise ctypes.WinError(ctypes.get_last_error())
        self.uia = comtypes.client.CreateObject(UIA.CUIAutomation, interface=UIA.IUIAutomation)
        start, self.info = StartupInfo(), ProcessInfo()
        start.cb, start.desktop = ctypes.sizeof(start), name
        command = ctypes.create_unicode_buffer(" ".join('"%s"' % a for a in (exe,) + files))
        if not kernel32.CreateProcessW(exe, command, None, None, False, 0, None, None, ctypes.byref(start),
                                       ctypes.byref(self.info)):
            raise ctypes.WinError(ctypes.get_last_error())
        try:
            self.main = self.wait(lambda: next((h for h in self.windows() if user32.GetMenu(h)), None), "the main window")
            if files:
                self.wait(lambda: self.status() and "to start" not in self.status(), "the file to open")
        except Exception:
            self.close()
            raise

    def close(self):
        """Ends the program if it is still running (only the copy this test started)."""
        if self.running():
            kernel32.TerminateProcess(self.info.process, 1)
            kernel32.WaitForSingleObject(self.info.process, 5000)
        kernel32.CloseHandle(self.info.process)
        kernel32.CloseHandle(self.info.thread)
        self.uia = None
        if self.desktop:
            user32.SetThreadDesktop(self.old_desktop)
            user32.CloseDesktop(self.desktop)

    def running(self):
        return kernel32.WaitForSingleObject(self.info.process, 0) == 0x102

    def wait(self, condition, what, seconds=WAIT):
        end = time.monotonic() + seconds
        while time.monotonic() < end:
            result = condition()
            if result:
                return result
            time.sleep(0.03)
        raise AssertionError("gave up waiting for " + what)

    def settle(self):
        """Waits until the program has dealt with everything sent to it."""
        for _ in range(3):
            user32.SendMessageTimeoutW(self.main, 0, 0, 0, 2, 5000, None)
            time.sleep(0.02)

    # ---- windows ----
    def windows(self):
        found = []

        def each(hwnd, _):
            pid = w.DWORD()
            user32.GetWindowThreadProcessId(w.HWND(hwnd), ctypes.byref(pid))
            if pid.value == self.info.pid and user32.IsWindowVisible(w.HWND(hwnd)):
                found.append(hwnd)
            return True

        user32.EnumDesktopWindows(self.desktop, ENUM(each), 0)
        return found

    def dialog(self, title=None, below=()):
        """Waits for a dialog above the windows in 'below', with the title given if any."""
        def find():
            for hwnd in self.windows():
                if hwnd != self.main and hwnd not in below and class_of(hwnd) == "#32770" and \
                        (title is None or text_of(hwnd) == title):
                    return hwnd
        return self.wait(find, "the dialog " + (title or "to open"))

    def gone(self, hwnd):
        self.wait(lambda: not user32.IsWindow(w.HWND(hwnd)) or not user32.IsWindowVisible(w.HWND(hwnd)),
                  "a dialog to close")
        self.settle()

    def cancel(self, dialog):
        """Closes a dialog as its Cancel button does. Escape and F1 in a dialog need keys from a real keyboard, which
        a hidden desktop can't have: see --real-keys."""
        user32.PostMessageW(self.named(dialog, "Cancel"), 0xF5, 0, 0)
        self.gone(dialog)

    def children(self, hwnd):
        found = []
        user32.EnumChildWindows(hwnd, ENUM(lambda h, _: found.append(h) or True), 0)
        return found

    def controls(self, hwnd):
        """The controls Tab should reach."""
        result = []
        for h in self.children(hwnd):
            style = user32.GetWindowLongW(h, -16)
            # The arrows of a number field are part of the field, not a stop of their own
            if style & WS_TABSTOP and style & WS_VISIBLE and not style & WS_DISABLED and \
                    class_of(h) != "msctls_updown32" and \
                    user32.IsWindowVisible(w.HWND(h)):
                result.append(h)
        return result

    def focus(self):
        info = GuiInfo()
        info.cb = ctypes.sizeof(info)
        user32.GetGUIThreadInfo(self.info.tid, ctypes.byref(info))
        return info.focus

    def status(self):
        bar = next((h for h in self.children(self.main) if class_of(h).startswith("msctls_statusbar32")), None)
        if not bar:
            return ""
        try:
            name = self.uia.ElementFromHandle(bar).FindFirst(UIA.TreeScope_Children, self.uia.CreateTrueCondition())
            return (name.CurrentName or "") if name else ""
        except comtypes.COMError:  # the bar isn't ready yet: the program is still starting
            return ""

    # ---- keyboard and menus ----
    def in_front(self):
        """Whether the program, or its help page, has the keyboard."""
        front = user32.GetForegroundWindow()
        pid = w.DWORD()
        user32.GetWindowThreadProcessId(w.HWND(front), ctypes.byref(pid))
        return pid.value == self.info.pid

    def key(self, vk, *modifiers, to=None):
        if REAL_KEYS:
            if not self.in_front():
                user32.SetForegroundWindow(w.HWND(next(iter(self.windows()), self.main)))
            self.wait(self.in_front, "the program to be in front, so no keys were typed", 5)
            type_keys(*modifiers, vk)
            time.sleep(0.05)
            self.settle()
            return
        target = to or self.focus() or self.main
        thread = user32.GetWindowThreadProcessId(w.HWND(target), None)
        mine = kernel32.GetCurrentThreadId()
        user32.AttachThreadInput(mine, thread, True)
        try:
            state = (ctypes.c_ubyte * 256)()
            for m in modifiers:
                state[m] = 0x80
            user32.SetKeyboardState(state)
            alt = ALT in modifiers
            scan = user32.MapVirtualKeyW(vk, 0) << 16 | 1 | (1 << 29 if alt else 0)
            if vk in (END, HOME, RIGHT, DOWN):
                scan |= 1 << 24
            user32.PostMessageW(target, 0x104 if alt else 0x100, vk, scan)
            self.settle()
            user32.SetKeyboardState((ctypes.c_ubyte * 256)())
        finally:
            user32.AttachThreadInput(mine, thread, False)

    def menu(self, text):
        """Chooses a menu command by its text, without & or the shortcut."""
        bar = user32.GetMenu(self.main)
        for i in range(user32.GetMenuItemCount(bar)):
            sub = user32.GetSubMenu(bar, i)
            for j in range(user32.GetMenuItemCount(sub)):
                buffer = ctypes.create_unicode_buffer(256)
                user32.GetMenuStringW(sub, j, buffer, 256, 0x400)
                if buffer.value.split("\t")[0].replace("&", "") == text:
                    user32.PostMessageW(self.main, 0x111, user32.GetMenuItemID(sub, j), 0)
                    return
        raise AssertionError("there is no menu command " + text)

    # ---- what a screen reader reads ----
    def element(self, hwnd):
        return self.uia.ElementFromHandle(hwnd)

    def name(self, hwnd):
        """A control's name, without the colon of the label it may come from."""
        return (self.element(hwnd).CurrentName or "").rstrip(":")

    def value(self, hwnd):
        """The value of a text field or choice; None for a control that has none."""
        element = self.element(hwnd)
        pattern = element.GetCurrentPattern(UIA.UIA_ValuePatternId)
        if pattern:
            return pattern.QueryInterface(UIA.IUIAutomationValuePattern).CurrentValue
        pattern = element.GetCurrentPattern(UIA.UIA_LegacyIAccessiblePatternId)
        return pattern.QueryInterface(UIA.IUIAutomationLegacyIAccessiblePattern).CurrentValue if pattern else None

    def texts(self, hwnd):
        """All the text in a window."""
        parts = self.element(hwnd).FindAll(UIA.TreeScope_Descendants, self.uia.CreateTrueCondition())
        return " ".join(parts.GetElement(i).CurrentName or "" for i in range(parts.Length))

    def named(self, window, name):
        for h in self.controls(window):
            if self.name(h) == name:
                return h
        raise AssertionError("there is no control named %s; there are: %s" %
                             (name, ", ".join(self.name(h) for h in self.controls(window))))

    def tab_to(self, window, name):
        """Moves to a control with Tab, as a person would."""
        target = self.named(window, name)
        for _ in range(len(self.controls(window)) + 1):
            if self.focus() == target:
                return target
            self.key(TAB)
        raise AssertionError("Tab doesn't reach " + name)

    def selected(self, table):
        """The name of a list's selected row."""
        pattern = self.element(table).GetCurrentPattern(UIA.UIA_SelectionPatternId)
        rows = pattern.QueryInterface(UIA.IUIAutomationSelectionPattern).GetCurrentSelection()
        return rows.GetElement(0).CurrentName if rows.Length else ""


def check_controls(app, report, window, where):
    """Every control has a name, a proper type and, for fields, a value; Tab reaches each one and comes round again."""
    expected = app.controls(window)
    report.check(expected, where + ": no controls were found")
    names = []
    for h in expected:
        name = app.name(h)
        names.append(name)
        kind = app.element(h).CurrentControlType
        report.check(name.strip(), "%s: a control of class %s has no name" % (where, class_of(h)))
        report.check(kind not in (UIA.UIA_PaneControlTypeId, UIA.UIA_CustomControlTypeId),
                     "%s: %s has no proper control type" % (where, name))
        if kind == UIA.UIA_ComboBoxControlTypeId:
            report.check(app.value(h), "%s: %s has no value" % (where, name))
    repeated = sorted({n for n in names if names.count(n) > 1})
    report.check(not repeated, "%s: more than one control is named %s" % (where, ", ".join(repeated)))
    reached = []
    for _ in range(len(expected) + 3):
        h = app.focus()
        if h in reached:
            break
        reached.append(h)
        app.key(TAB)
    for h in expected:
        report.check(h in reached, "%s: Tab doesn't reach %s" % (where, app.name(h)))
    report.note("%s: %s" % (where, "; ".join(
        n + (" = " + v if v and v != n else "") for n, v in ((app.name(h), app.value(h)) for h in reached if h in expected))))
    return reached


def help_page(app, title, below):
    """Waits for the help dialog and its page. Returns the dialog and the page's text."""
    dialog = app.dialog(below=below)

    def page():
        found = app.element(dialog).FindFirst(
            UIA.TreeScope_Descendants, app.uia.CreatePropertyCondition(UIA.UIA_ControlTypePropertyId,
                                                                       UIA.UIA_DocumentControlTypeId))
        if not found:
            return None
        parts = found.FindAll(UIA.TreeScope_Descendants, app.uia.CreateTrueCondition())
        text = " ".join(parts.GetElement(i).CurrentName or "" for i in range(parts.Length))
        return text if "Press Escape" in text else None

    started = time.monotonic()
    try:
        text = app.wait(page, "the help page for " + title, PAGE_WAIT)
    except AssertionError as error:
        # Says what was there instead, as this may happen only on a computer nobody can look at
        inside = "; ".join("%s '%s'" % (class_of(c), text_of(c)[:60]) for c in app.children(dialog))
        said = app.texts(dialog)[:300]
        raise AssertionError("%s. The window '%s' holds: %s. It reads: %s" % (error, text_of(dialog), inside, said))
    taken = time.monotonic() - started
    if taken > 5:
        print("  The help page for %s took %.0f seconds to appear" % (title, taken))
    return dialog, text


def check_help(app, report, window, where):
    """F1 on each control shows help that can be read and has the focus; Escape closes it and returns to the control."""
    parents = [app.main, window]
    for h in app.controls(window):
        name = app.name(h)
        what = "%s: help for %s" % (where, name)
        for _ in range(len(app.controls(window)) + 1):
            if app.focus() == h:
                break
            app.key(TAB)
        app.key(F1)
        try:
            dialog, text = help_page(app, name, parents)
        except AssertionError as error:
            report.check(False, "%s: %s" % (what, error))
            return
        title = text_of(dialog)
        report.check(title.startswith("Help: ") and len(text) > 60, what + " is missing or very short")
        report.check("No help is available" not in text, what + " says there is none")
        page = [c for c in app.children(dialog) if class_of(c).startswith("Chrome_")]

        def in_page():
            focus = app.focus()
            return focus and (focus in page or class_of(focus).startswith("Chrome_"))

        try:
            app.wait(in_page, "focus", 3)
            report.check(True, "")
        except AssertionError:
            report.check(False, what + " doesn't have the focus, so it wouldn't be read (focus is in %s)" %
                         (class_of(app.focus()) if app.focus() else "nothing"))
        close_help(app, dialog)
        try:
            app.wait(lambda: app.focus() == h, "focus", 3)
        except AssertionError:
            report.check(False, what + ": closing it doesn't return to the control")


def close_help(app, dialog):
    """Presses Escape in the help page."""
    page = [c for c in app.children(dialog) if class_of(c).startswith("Chrome_")]
    app.key(ESCAPE, to=page[-1] if page else None)
    app.gone(dialog)


# ---- The groups of checks ----

def main_window(exe, templates, report):
    app = App(exe, os.path.join(templates, "Roland SE-02.toml"))
    try:
        report.check(app.status().startswith("Opened Roland SE-02"), "opening isn't announced: " + app.status())
        check_controls(app, report, app.main, "Main window")
        parameters = app.tab_to(app.main, "Parameters")

        # Bank select is among the first rows
        app.key(HOME)
        for _ in range(6):
            if app.selected(parameters).startswith("Bank select"):
                break
            app.key(DOWN)
        app.key(ENTER)
        report.check("program change" in app.status(), "placing Bank select says: " + app.status())
        report.note("Placing Bank select says: " + app.status())
        app.key(HOME)
        app.key(ENTER)
        report.check("step down and up" in app.status(),
                     "placing Program change says: " + app.status())
        report.note("Placing Program change says: " + app.status())

        controls = app.tab_to(app.main, "Template controls")
        app.key(HOME)
        moved = app.selected(controls)
        app.key(RIGHT, ALT)
        report.check(app.focus() == controls, "Alt+Right moves the focus off the template controls list")
        # Nothing extra is announced: the control's new row is selected, so that is read
        report.check(moved == "Page 1, knob 1" and app.selected(controls) == "Page 1, knob 2",
                     "Alt+Right on %s selects %s" % (moved, app.selected(controls)))
        app.key(ord("Z"), CTRL)
        report.check(app.status().lower().startswith("undid") or "undo" in app.status().lower(),
                     "Ctrl+Z says: " + app.status())
        report.note("Ctrl+Z says: " + app.status())
        app.key(ord("Y"), CTRL)
        report.check(app.status().lower().startswith("redid") or "redo" in app.status().lower(),
                     "Ctrl+Y says: " + app.status())
        report.note("Ctrl+Y says: " + app.status())
    finally:
        app.close()


def main_help(exe, templates, report):
    app = App(exe, os.path.join(templates, "Roland SE-02.toml"))
    try:
        check_help(app, report, app.main, "Main window")
        app.key(F1, SHIFT)
        dialog, text = help_page(app, "the keyboard shortcuts", [app.main])
        report.check(text_of(dialog) == "Keyboard shortcuts" and "Ctrl" in text,
                     "Shift+F1 shows %s, not the shortcuts: %s" % (text_of(dialog), text[:200]))
        close_help(app, dialog)
        app.menu("About K-MIDI")
        dialog = app.dialog("About K-MIDI")
        said = app.texts(dialog)
        report.check(re.search(r"K-MIDI \d+\.\d+\.\d+", said), "the About box doesn't give the version")
    finally:
        app.close()


def dialog_checks(command, title, template, fields=()):
    """'fields' are the names its first controls should have, in order."""
    def run(exe, templates, report):
        app = App(exe, os.path.join(templates, template))
        try:
            app.menu(command)
            dialog = app.dialog(title)
            names = [app.name(h) for h in app.controls(dialog)][:len(fields)]
            report.check(names == list(fields), "%s: the fields are named %s" % (title, "; ".join(names)))
            check_controls(app, report, dialog, title)
            if command == "Wheels, touch strip and pedals...":
                pedal_names(app, report, dialog)
            app.cancel(dialog)
        finally:
            app.close()
    return run


def pedal_names(app, report, dialog):
    """The CC and channel fields are renamed for a switch pedal, and back again."""
    seen = {}
    choice = app.tab_to(dialog, "Controller")
    app.key(HOME)
    for _ in range(12):
        value = app.value(choice)
        if value in seen:
            break
        seen[value] = [app.name(h) for h in app.controls(dialog)]
        app.key(DOWN)
    switches = [v for v, names in seen.items() if "Tip CC number" in names and "Tip MIDI channel" in names]
    others = [v for v, names in seen.items() if "CC number" in names and "MIDI channel" in names]
    report.check(switches, "no pedal's fields are called Tip CC number and Tip MIDI channel")
    report.check(others, "no controller's fields are called CC number and MIDI channel")
    report.note("Controllers: " + "; ".join(seen))


def edit_dialogs(exe, templates, report):
    app = App(exe, os.path.join(templates, "Boss DR-880.kmt"))
    try:
        table = app.tab_to(app.main, "Template controls")
        app.key(HOME)
        kinds = {}
        for _ in range(40):  # the first knob, step button and note button that send something
            row = app.selected(table)
            app.key(ENTER)
            try:
                dialog = app.wait(lambda: next((h for h in app.windows() if h != app.main and app.controls(h)), None),
                                  "", 1)
            except AssertionError:
                app.key(DOWN)
                continue
            names = [app.name(h) for h in app.controls(dialog)]
            kind = "note button" if "Note" in names else "button" if "When pressed" in names else "knob"
            if kind not in kinds:
                kinds[kind] = row
                where = "Edit, %s" % kind
                check_controls(app, report, dialog, where)
            app.cancel(dialog)
            report.check(app.focus() == table, "closing the Edit dialog doesn't return to the list")
            if len(kinds) == 3:
                break
            app.key(DOWN)
        report.check(len(kinds) == 3, "only found these kinds of control to edit: " + ", ".join(kinds))
    finally:
        app.close()


def closing(exe, templates, report):
    for answer in ("Yes", "No"):
        app = App(exe, os.path.join(templates, "Roland SE-02.toml"))
        try:
            app.tab_to(app.main, "Parameters")
            app.key(HOME)
            app.key(ENTER)
            user32.PostMessageW(app.main, 0x10, 0, 0)
            question = app.dialog("Save changes")
            said = app.texts(question)
            report.check("Save changes to this template?" in said, "the question is: " + said)
            buttons = {app.name(h): h for h in app.children(question) if class_of(h) == "Button"}
            report.check(sorted(buttons) == ["No", "Yes"], "the question's buttons are " + ", ".join(buttons))
            user32.PostMessageW(buttons[answer], 0xF5, 0, 0)
            if answer == "Yes":
                save = app.dialog("Save MIDI template", below=[question])
                user32.PostMessageW(save, 0x111, 2, 0)  # Cancel
                app.gone(save)
                time.sleep(0.5)
                report.check(app.running() and app.main in app.windows(), "cancelling the save closes the program")
            else:
                app.wait(lambda: not app.running(), "the program to close")
                report.check(True, "")
        finally:
            app.close()


def dialog_keys(command, title, template):
    """F1 on every control of a dialog, then Escape to close it. Needs --real-keys."""
    def run(exe, templates, report):
        app = App(exe, os.path.join(templates, template))
        try:
            app.menu(command)
            escape_closes(app, report, app.dialog(title), title)
        finally:
            app.close()
    return run


def escape_closes(app, report, dialog, where):
    check_help(app, report, dialog, where)
    before = len(app.windows())
    app.key(ESCAPE)
    try:
        app.gone(dialog)
        report.check(len(app.windows()) == before - 1 and app.main in app.windows(),
                     where + ": Escape closes more than the dialog")
    except AssertionError:
        report.check(False, where + ": Escape doesn't close the dialog")


def edit_keys(exe, templates, report):
    app = App(exe, os.path.join(templates, "Boss DR-880.kmt"))
    try:
        table = app.tab_to(app.main, "Template controls")
        # Page 1's first knob and first button, and page 2's first button, which plays a note
        for row, where in ((0, "Edit, knob"), (8, "Edit, button"), (24, "Edit, note button")):
            app.key(HOME)
            for _ in range(row):
                app.key(DOWN)
            app.key(ENTER)
            escape_closes(app, report, app.dialog(), where)
            report.check(app.focus() == table, where + ": closing it doesn't return to the list")
    finally:
        app.close()


REAL_KEY_GROUPS = {
    "keys in the main window": main_help,
    "keys in the edit control dialog": edit_keys,
    "keys in MIDI channels": dialog_keys("MIDI channels...", "MIDI channels", "Boss DR-880.kmt"),
    "keys in copy pages": dialog_keys("Copy pages for another channel...", "Copy pages for another channel",
                                      "Moog Voyager.kmt"),
    "keys in keyboard zones": dialog_keys("Keyboard zones...", "Keyboard zones", "Boss DR-880.kmt"),
    "keys in wheels and pedals": dialog_keys("Wheels, touch strip and pedals...", "Wheels, touch strip and pedals",
                                             "Moog Voyager.kmt"),
    "keys in picture and MIDI output": dialog_keys("Picture and MIDI output...", "Picture and MIDI output",
                                                   "Moog Voyager.kmt"),
}

GROUPS = {
    "main window": main_window,
    "main window help": main_help,
    "edit control": edit_dialogs,
    "closing": closing,
    "MIDI channels": dialog_checks("MIDI channels...", "MIDI channels", "Boss DR-880.kmt"),
    "copy pages": dialog_checks("Copy pages for another channel...", "Copy pages for another channel", "Moog Voyager.kmt",
                                ("First page to copy", "Last page to copy", "Channel for the copies")),
    "keyboard zones": dialog_checks("Keyboard zones...", "Keyboard zones", "Boss DR-880.kmt",
                                    ("Zone", "Highest key", "MIDI channel", "Transpose (semitones)", "Colour",
                                     "Velocity curve", "Priority", "Turn this zone off")),
    "wheels and pedals": dialog_checks("Wheels, touch strip and pedals...", "Wheels, touch strip and pedals",
                                       "Moog Voyager.kmt",
                                       ("Controller", "Sends", "MIDI channel", "Lowest value", "Highest value")),
    "picture and MIDI output": dialog_checks("Picture and MIDI output...", "Picture and MIDI output", "Moog Voyager.kmt",
                                             ("Picture", "Choose picture...")),
}


def run_group(name, exe, templates):
    report = Report(name)
    result = []

    def work():  # a new thread each time, as a thread that has used a desktop may not be able to change it
        comtypes.CoInitializeEx(0)
        try:
            (REAL_KEY_GROUPS if REAL_KEYS else GROUPS)[name](exe, templates, report)
        except AssertionError as error:
            report.check(False, str(error))
        except Exception:
            report.check(False, traceback.format_exc())
        result.append(True)

    thread = threading.Thread(target=work, daemon=True)
    thread.start()
    thread.join(170)
    if not result:
        report.check(False, "this group didn't finish in time")
    return report


def main():
    global REAL_KEYS
    arguments = [a for a in sys.argv[1:] if a != "--real-keys"]
    REAL_KEYS = "--real-keys" in sys.argv
    if len(arguments) < 2:
        sys.exit(__doc__)
    if REAL_KEYS and not os.environ.get("CI"):
        sys.exit("--real-keys opens windows and types into them, which would disturb whoever is using this computer, so it "
                 "only runs on a build machine. Run the test without it here.")
    exe, templates = os.path.abspath(arguments[0]), os.path.abspath(arguments[1])
    if not os.path.isfile(exe):
        sys.exit("There is no program at %s. Build it first." % exe)
    names = arguments[2:] or list(REAL_KEY_GROUPS if REAL_KEYS else GROUPS)
    if os.environ.get("CI") and not REAL_KEYS and not arguments[2:]:
        # On GitHub's Windows computers a web view on a hidden desktop never loads its page, though it does on the
        # visible one, so these checks are made with --real-keys there
        names.remove("main window help")
        print("main window help: not checked here, as help pages don't load on a build machine's hidden desktop. Run this "
              "again with --real-keys for it.")
    with concurrent.futures.ThreadPoolExecutor(1 if REAL_KEYS else 3) as pool:  # there is only one real keyboard
        reports = list(pool.map(lambda n: run_group(n, exe, templates), names))
    for report in reports:
        print("%s: %d checks, %d failed" % (report.name, report.checks, report.failures))
        for line in report.lines:
            print("  " + line)
    failures = sum(r.failures for r in reports)
    print("%d checks, %d failed" % (sum(r.checks for r in reports), failures))
    sys.stdout.flush()
    os._exit(1 if failures else 0)


if __name__ == "__main__":
    main()
