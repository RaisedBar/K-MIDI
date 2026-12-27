"""Records the control change (CC) value a synthesizer sends for each position of its switches.

Windows only. Needs Python 3.8 or later and nothing else. Run it from the project folder:

    python tools/record-switches.py

It asks for a MIDI input, then a switch's name, then the name of each position as you move the switch. Everything is
printed as plain text, and saved after every position to a new text file in the current folder.
"""
import ctypes
import datetime
import sys
import threading
import time

CALLBACK_FUNCTION = 0x30000
MIM_DATA = 0x3C3
SETTLE_SECONDS = 0.2  # how long to wait after Enter for messages still on their way


class MidiInCaps(ctypes.Structure):
    _fields_ = [("manufacturer", ctypes.c_ushort), ("product", ctypes.c_ushort), ("version", ctypes.c_uint),
                ("name", ctypes.c_wchar * 32), ("support", ctypes.c_uint)]


class Received:
    """The control changes received, as (channel from 1, CC number, value). Filled from the MIDI driver's thread."""

    def __init__(self):
        self._lock = threading.Lock()
        self._changes = []

    def message(self, packed):
        status = packed & 0xFF
        if status & 0xF0 == 0xB0:
            with self._lock:
                self._changes.append(((status & 0x0F) + 1, (packed >> 8) & 0x7F, (packed >> 16) & 0x7F))

    def take(self):
        with self._lock:
            changes, self._changes = self._changes, []
        return changes


class WindowsInput:
    def __init__(self):
        self._winmm = ctypes.WinDLL("winmm")
        self._handle = ctypes.c_void_p()
        callback_type = ctypes.WINFUNCTYPE(None, ctypes.c_void_p, ctypes.c_uint, ctypes.c_size_t, ctypes.c_size_t,
                                           ctypes.c_size_t)
        self._winmm.midiInOpen.argtypes = [ctypes.POINTER(ctypes.c_void_p), ctypes.c_uint, callback_type,
                                           ctypes.c_size_t, ctypes.c_uint]
        self._winmm.midiInGetDevCapsW.argtypes = [ctypes.c_size_t, ctypes.POINTER(MidiInCaps), ctypes.c_uint]
        for name in ("midiInStart", "midiInReset", "midiInClose"):
            getattr(self._winmm, name).argtypes = [ctypes.c_void_p]
        self._callback_type = callback_type

    def names(self):
        names = []
        for device in range(self._winmm.midiInGetNumDevs()):
            caps = MidiInCaps()
            failed = self._winmm.midiInGetDevCapsW(device, ctypes.byref(caps), ctypes.sizeof(caps))
            names.append("Unknown input" if failed else caps.name)
        return names

    def open(self, device, received):
        def on_message(_handle, kind, _instance, data, _time):
            if kind == MIM_DATA:
                received.message(data)

        self._callback = self._callback_type(on_message)  # kept, as the driver goes on calling it
        error = self._winmm.midiInOpen(ctypes.byref(self._handle), device, self._callback, 0, CALLBACK_FUNCTION)
        if error == 4:
            return "Another program is using that input. Close it, then try again."
        if not error:
            error = self._winmm.midiInStart(self._handle)
        return "Windows couldn't open that input (error %d). Unplug the synth, plug it in and try again." % error \
            if error else None

    def close(self):
        if self._handle:
            self._winmm.midiInReset(self._handle)
            self._winmm.midiInClose(self._handle)
            self._handle = ctypes.c_void_p()


def choose_input(midi_input, received, ask):
    """Asks for an input until one opens. Returns its name, or None if there are none or the user stops."""
    while True:
        names = midi_input.names()
        if not names:
            print("No MIDI inputs were found. Connect the synth by USB, turn it on, and run this again.")
            return None
        print("MIDI inputs:")
        for number, name in enumerate(names, 1):
            print("%d: %s" % (number, name))
        answer = ask("Number of the synth's input, or Enter to stop: ").strip()
        if not answer:
            return None
        if not answer.isdigit() or not 1 <= int(answer) <= len(names):
            print("Type a number from 1 to %d." % len(names))
            continue
        problem = midi_input.open(int(answer) - 1, received)
        if not problem:
            return names[int(answer) - 1]
        print(problem)


def record_switch(switch, received, ask, write, settle=SETTLE_SECONDS):
    """Records each position of one switch."""
    print("Move the switch away from its first position and back. Then type that position's name and press Enter.")
    print("Do the same for each other position: move to it, type its name, press Enter.")
    print("Press Enter without a name when the switch is done.")
    received.take()  # anything moved before now doesn't count
    write("")
    write("Switch: " + switch)
    switch_cc = None
    names_by_value = {}
    while True:
        position = ask("Position name, or Enter if done: ").strip()
        if not position:
            break
        time.sleep(settle)
        changes = received.take()
        if not changes:
            print("Nothing was received, so %s wasn't recorded. Move the switch off this position and back, then type "
                  "its name again. If that never works, check that the synth's CC output is set to USB." % position)
            continue
        # The switch's own CC if it is known and was sent; otherwise the last one sent
        own = [c for c in changes if c[:2] == switch_cc]
        channel, cc, value = (own or changes)[-1]
        if switch_cc and not own:
            print("Note: this came on CC %d, channel %d, not CC %d, channel %d as before." %
                  (cc, channel, switch_cc[1], switch_cc[0]))
        if switch_cc is None:
            switch_cc = (channel, cc)
        line = "%s: CC %d, value %d, channel %d" % (position, cc, value, channel)
        others = sorted({c[1] for c in changes} - {cc})
        if others:
            line += " (also received: CC %s)" % ", ".join(map(str, others))
        print("Recorded " + line)
        write(line)
        earlier = names_by_value.get((channel, cc, value))
        if earlier and earlier != position:
            print("Note: that is the same value as %s. If the switch hadn't moved, move it and type %s again." %
                  (earlier, position))
        names_by_value[(channel, cc, value)] = position


def main(midi_input, received, ask=input, path=None):
    print("This records the CC value a synth sends for each position of its switches.")
    print("First set the synth to send control changes over USB.")
    source = choose_input(midi_input, received, ask)
    if source is None:
        return 1
    path = path or datetime.datetime.now().strftime("switches-%Y-%m-%d-%H%M%S.txt")
    try:
        with open(path, "x", encoding="utf-8") as output:
            def write(line):
                output.write(line + "\n")
                output.flush()

            write("Input: " + source)
            print("Listening to %s. Saving to %s." % (source, path))
            while True:
                switch = ask("Switch name, or Enter to finish: ").strip()
                if not switch:
                    break
                record_switch(switch, received, ask, write)
    except OSError as error:
        print("Couldn't save to %s: %s. Run this from a folder you can write to." % (path, error.strerror))
        return 1
    print("Finished. The values are in %s." % path)
    return 0


if __name__ == "__main__":
    if sys.platform != "win32":
        sys.exit("This program only runs on Windows.")
    windows_input = WindowsInput()
    try:
        sys.exit(main(windows_input, Received()))
    except (KeyboardInterrupt, EOFError):
        print("\nStopped. Everything recorded so far is saved.")
    finally:
        windows_input.close()
