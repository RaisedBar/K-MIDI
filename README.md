# K-MIDI

K-MIDI makes **MIDI templates for Native Instruments Kontrol S MK3 keyboards** (`.kmt` files) from
instrument definitions, and lets you choose which knob or button each of the instrument's parameters is on.

It is built with wxWidgets using standard Windows controls, so it works with screen readers (NVDA, JAWS,
Narrator), and every command can be reached from the keyboard.

- [What it reads](#what-it-reads)
- [Installing](#installing)
- [Building](#building)
- [Running](#running)
- [The window](#the-window)
- [Making a template](#making-a-template)
- [Menus and keyboard shortcuts](#menus-and-keyboard-shortcuts)
- [Undo and redo](#undo-and-redo)
- [The automatic layout](#the-automatic-layout)
- [Editing a control](#editing-a-control)
- [Templates the program writes](#templates-the-program-writes)
- [Opening an existing template](#opening-an-existing-template)
- [Instruments with two parts](#instruments-with-two-parts)
- [Keyboard zones](#keyboard-zones)
- [Wheels, touch strip and pedals](#wheels-touch-strip-and-pedals)
- [Picture and MIDI output](#picture-and-midi-output)
- [Finished templates](#finished-templates)
- [Instrument file formats](#instrument-file-formats)
- [Screen reader support](#screen-reader-support)
- [Using K-MIDI on a Mac](#using-k-midi-on-a-mac)
- [Limitations and things not yet known](#limitations-and-things-not-yet-known)
- [Source code](#source-code)
- [Tests](#tests)

## What it reads

| File | What K-MIDI uses from it |
| --- | --- |
| Cakewalk instrument definitions (`.ins`) | Controller (CC) names and note names. RPN and NRPN names are listed but can't be placed (see [Limitations](#limitations-and-things-not-yet-known)). |
| Asp instruments (`.toml`) | Controller names, ranges and value names, note names, and virtual instruments' macros. |
| REAPER bank files (`.reabank`) | Bank and preset names only: these files have no controller names. |
| Kontrol MIDI templates (`.kmt`) | A template made earlier, or made in Komplete Kontrol, to change and save again. |

All four formats also read presets (banks and programs). Any instrument can have program change controls: the
parameters list offers *Program change* first (see [Program change](#program-change)).

## Installing

K-MIDI is portable: there is nothing to install. On 64-bit Windows 10 or 11, download
`K-MIDI-<version>-portable.zip` from the [releases page](https://github.com/RaisedBar/K-MIDI/releases), unzip it
anywhere (a USB drive, for example) and run `K-MIDI.exe` from the `K-MIDI-<version>` folder. K-MIDI keeps no settings
and writes nothing to the registry, so to remove it, delete the folder. The F1 help uses Microsoft Edge's web view, which
keeps a cache in a folder called `K-MIDI help` among Windows' temporary files; you can delete that at any time.

Version 0.1.0 also had an installer. If you used it, remove that version from Settings > Apps.

K-MIDI isn't code-signed yet, so Windows SmartScreen may say it doesn't recognise the program. Choose More info, then
Run anyway.

### On a Mac

On macOS 11 or later, download `K-MIDI-<version>-mac.zip`, unzip it (double-click it in Finder) and move
`K-MIDI.app` to your Applications folder, or anywhere else. It runs on Apple Silicon and Intel Macs. It keeps no
settings, so to remove it, move it to the Bin. See [Using K-MIDI on a Mac](#using-k-midi-on-a-mac) for what's
different on a Mac.

K-MIDI isn't signed with an Apple Developer ID or notarised yet, so the first time you open it macOS says it can't
check it for malicious software and won't open it. Choose Done, then open System Settings > Privacy & Security,
find the message about K-MIDI near the bottom and choose Open Anyway. You only need to do this once.

## Building

You need:

- Visual Studio 2022 with the C++ desktop workload (it includes CMake)
- [vcpkg](https://github.com/microsoft/vcpkg), with the `VCPKG_ROOT` environment variable set to where it is

vcpkg installs the libraries listed in `vcpkg.json` the first time you configure: wxWidgets, nlohmann-json (JSON)
and toml++ (TOML).

```
cmake --preset windows-vs2022
cmake --build --preset windows-release
ctest --preset windows-tests
```

This makes `build/windows-vs2022/Release/K-MIDI.exe`. To work in Visual Studio, open
`build/windows-vs2022/KMidi.sln`; KMidi is the startup project. Use `windows-debug` in place of
`windows-release` for a debug build.

On macOS (Xcode and vcpkg), use the `macos-xcode` presets, which make `K-MIDI.app`:

```
cmake --preset macos-xcode
cmake --build --preset macos-release
ctest --preset macos-tests
```

That builds for the Mac's own processor. The macOS version hasn't been tried with VoiceOver yet: see
[Using K-MIDI on a Mac](#using-k-midi-on-a-mac).

### Making the Windows portable zip

In PowerShell:

```
.\packaging\make-windows-portable.ps1
```

It builds Release, runs the tests, collects `K-MIDI.exe`, the DLLs it uses and the Visual C++ runtime in a
`K-MIDI-<version>` folder (`cmake --install`), and zips that folder as
`build/windows-vs2022/portable/K-MIDI-<version>-portable.zip`. The version comes from `project(... VERSION ...)` in
`CMakeLists.txt`; change it there (and in `vcpkg.json`) before making a new release.

GitHub Actions also makes the zip on every push (`.github/workflows/windows.yml`), and runs the accessibility checks on
it (see [Tests](#tests)). It is under Artifacts on the run's page.

### Making the Mac app

On a Mac with Xcode, CMake and vcpkg, from the project folder:

```
packaging/make-mac-portable.sh
```

This builds Release twice, for Apple Silicon and for Intel (presets `macos-arm64` and `macos-x64`, which use the
vcpkg triplets in `triplets/` so the libraries also work on macOS 11), and runs the tests. It then joins the two
into one universal `K-MIDI.app`, signs it ad hoc and zips it as `build/macos/K-MIDI-<version>-mac.zip`. The libraries
are linked statically, so the app has nothing else to install.

You don't need a Mac for this: GitHub Actions runs the same script (`.github/workflows/mac.yml`) on every push.
Download the zip from the run's page on the [Actions tab](https://github.com/RaisedBar/K-MIDI/actions), under
Artifacts. GitHub puts it in a zip of its own, so unzip that first. With the `gh` command:

```
gh run download --name K-MIDI-mac
```

### Publishing a release

Tag the release and attach the Windows and Mac portable zips:

```
git tag v0.1.0
git push origin v0.1.0
gh release create v0.1.0 build\windows-vs2022\portable\K-MIDI-0.1.0-portable.zip K-MIDI-0.1.0-mac.zip --title "K-MIDI 0.1.0" --notes "..."
```

Pushing the tag also runs the Mac build. When it finishes, download `K-MIDI-0.1.0-mac.zip` from it as above
before running `gh release create`, or add it afterwards with `gh release upload v0.1.0 K-MIDI-0.1.0-mac.zip`.

### After moving or renaming the project folder

This only affects a folder you've already built in. A fresh clone has no `build/` folder (it isn't in the
repository), so its first configure makes one for wherever it was cloned.

CMake writes the project folder's full path into everything it generates under `build/`, including the Visual
Studio solution and the Xcode project. If you move or rename the folder, those files still point at the old
place and the build fails. Configuring again doesn't fix this either, because CMake won't reuse a build folder
that was set up for a different source folder. Close the solution or project, delete the preset's build folder,
then configure again:

```
rmdir /s /q build\windows-vs2022
cmake --preset windows-vs2022
```

On macOS, run `rm -rf build/macos-xcode` and then `cmake --preset macos-xcode`. Nothing in `build/` needs to
be kept: it's all generated, and vcpkg reinstalls its libraries from its cache in a few seconds.

## Running

Start `K-MIDI.exe`, or give it files to open:

```
K-MIDI.exe "C:\Instruments\Nord Drum Poly.toml"
K-MIDI.exe "My Synth.kmt"
```

A `.kmt` file opens as a template, and any other file as an instrument. If you give it both, put the instrument
first (see [Opening an existing template](#opening-an-existing-template)).

## The window

From top to bottom, and in Tab order:

1. **Template name** (Alt+N): the name Komplete Kontrol shows for the template. It starts as the instrument's name.
2. **MIDI channel** (Alt+I), 1 to 16: the channel the knobs and buttons send on, unless a control has a channel
   of its own (see [Editing a control](#editing-a-control)). The wheels, pedals and touch strip are also set to it,
   and so are keyboard zones that use the template's channel.
3. **Colour** (Alt+O): the template's colour, or *The keyboard's default* to leave it to the keyboard.
4. **Parameters** list (Alt+P): the instrument's parameters, in this order: *Program change*, *Note*, then CCs, then
   RPNs, then NRPNs, each in number order. Its columns are:
   - *Parameter*: the name.
   - *Sends*: the message and number, e.g. "CC 74", or "Program change".
   - *Range*: "0 to 127", or "5 values" for a parameter whose values have names.
   - *Placed on*: the controls it is on, e.g. "Page 1, knob 3; page 8, knob 3 (channel 2)"; blank if it isn't
     placed; "Can't be sent" for RPNs and NRPNs.
5. **Place on a knob** (Alt+K) and **Place on a button** (Alt+U) buttons.
6. **Template controls** list (Alt+T): every control of every page. Each page lists knobs 1 to 8, then buttons 1 to 8, so
   a template with 2 pages has 32 rows. Its columns are:
   - *Control*: e.g. "Page 2, button 4".
   - *Label*: the text the keyboard shows for it; blank for an empty control.
   - *Sends*: e.g. "CC 74", followed by the parameter's name in brackets if the label is different, and the
     channel if the control has its own, e.g. "CC 74 (VCF Cutoff Frequency), channel 2"; "Program change";
     "Empty" for an empty control; "Kept from the template" for a control K-MIDI can't edit (see
     [Opening an existing template](#opening-an-existing-template)).
   - *Settings*: for a knob, its range and how it shows its value if that isn't as a whole number, e.g. "0 to 100,
     percent" or "0 to 127, volume in decibels". For a button, what it does and its colour, e.g. "Toggles 0 and 127, Mint", "Steps 0 to 39 by 1
     and wraps, Mint", "Steps down from 127 to 0 by 1 and wraps, Red", "Sends 64, Mint" or "127 while held, 0
     when released, Mint".
7. **Move left** (Alt+V), **Move right** (Alt+R), **Switch knob/button** (Alt+S), **Edit...** (Alt+D) and
   **Clear** (Alt+A) buttons, which act on the control selected in the template controls list.
8. The **status bar**, which shows the last message spoken (see
   [Screen reader support](#screen-reader-support)).

The window's title is the template's name, with "(changed)" after it when there are unsaved changes.

## Making a template

1. **Open an instrument** with File > Open instrument (Ctrl+O).
   - An `.ins` file usually defines many instruments, so you are asked to choose one.
   - A virtual Asp instrument is filled in from the instrument it is based on (see
     [Virtual instruments](#virtual-instruments)).
   - The parameters are placed on the controls automatically (see [The automatic layout](#the-automatic-layout)).
     You hear how many were placed on how many pages, e.g. "Opened Nord Drum (DJJ): 14 controllers placed on 2
     pages." If the instrument has RPNs or NRPNs, the status bar says how many can't be placed.
   - Opening an instrument replaces the current template. If it has unsaved changes, you are asked whether to save
     them first.
2. **Rearrange the controls** in the template controls list:
   - **Alt+Left / Alt+Right** move the selected control one place left or right, swapping it with the control it
     moves over (which may be empty). Moving right from knob 8 goes to knob 1 of the next page, and moving left
     from knob 1 goes to knob 8 of the previous page. Knobs only swap with knobs, and buttons with buttons. Moving
     right from the last control of the last page adds a page. Moving left from the first control says "Already
     the first control."
   - **Alt+Page Up / Alt+Page Down** move the control to the same place on the previous or next page, swapping it
     with the control there. Moving down from the last page adds a page.
   - **Ctrl+B** switches the control between a knob and a button. It goes to the same place in the other row if
     that is empty, or else to the first empty control after it (adding a page if needed). It keeps its label,
     but its range and behaviour are reset for its new kind of control.
   - **Enter**, **Ctrl+E** or a double click edits the control (see [Editing a control](#editing-a-control)).
   - **Delete** or **Backspace** clears the control.
   - The selection follows a control you move, so your screen reader reads it in its new place.
   - An empty control can't be moved, switched or edited: you hear "This control is empty."
3. **Place parameters** from the parameters list. Select one or more parameters (Shift and Ctrl select several),
   then:
   - **Enter**, **Ctrl+P** or a double click places each on a knob, or on a button if it is a switch (see
     [Switches](#switches)).
   - **Ctrl+K** (or the Place on a knob button) places them on knobs.
   - **Ctrl+Shift+K** (or the Place on a button button) places them on buttons.

   Each parameter goes on the first empty control of that kind starting at the control selected in the template
   controls list. If that control is a different kind (a button when placing on a knob, say), it starts at the
   first control of that kind on the same page. If there are no empty controls left, a page is added. Several
   parameters are placed one after another, in the order they are listed. A parameter that is already placed on
   the template's channel moves to its new control, so each parameter is on one control at most for each channel
   (controls given a channel of their own are left where they are). You hear where it went, e.g. "Cutoff is on
   page 1, knob 3." RPNs and NRPNs aren't placed, and a message lists them. Program change is placed differently:
   see [Program change](#program-change).
4. **Add or remove pages** from the Layout menu: Add page (Ctrl+Shift+N) adds an empty page at the end, and Remove
   empty pages at the end does what it says, always keeping at least one page. Native Instruments says the
   keyboard takes up to 16 pages, so saving a template with more warns you. **Automatic layout** (Ctrl+L) lays
   out the whole template again, after asking; it keeps the template's name, channel, colour and keyboard zones.
   **MIDI channels** (Ctrl+Shift+H) moves the template's parts to other channels: see
   [MIDI channels](#midi-channels). **Copy pages for another channel** and **Keyboard zones** are for
   instruments with two parts: see
   [Instruments with two parts](#instruments-with-two-parts). **Wheels, touch strip and pedals** sets what those
   send: see [Wheels, touch strip and pedals](#wheels-touch-strip-and-pedals). **Picture and MIDI output** sets
   the template's picture and the MIDI connection it sends from: see
   [Picture and MIDI output](#picture-and-midi-output).
5. **Undo** a change with Edit > Undo (Ctrl+Z), and redo it with Edit > Redo (Ctrl+Y). See
   [Undo and redo](#undo-and-redo).
6. **Set the template's name, MIDI channel and colour** at the top of the window.
7. **Save the template** with File > Save template (Ctrl+S). The first time, you choose where. The file name
   starts as the template's name, with any of `\ / : * ? " < > |` changed to `-`, and `.kmt` is added if you don't
   type an extension. Save template as (Ctrl+Shift+S) saves to a new file. Copy or import the file into Komplete
   Kontrol as you would any other MIDI template.

When you close the window with unsaved changes, you are asked "Save changes to this template?".
Yes saves, and the window stays open if you cancel the save; No closes without saving.

## Menus and keyboard shortcuts

F1 (Help > Help for the current item) describes the control with the focus, and Shift+F1 (Help > Keyboard
shortcuts) lists the most-used shortcuts. See [Help](#help).

**File**

| Command | Shortcut |
| --- | --- |
| Open instrument... | Ctrl+O |
| Open template... | Ctrl+Shift+O |
| Save template | Ctrl+S |
| Save template as... | Ctrl+Shift+S |
| Exit | |

**Edit**

| Command | Shortcut |
| --- | --- |
| Undo (the menu item names the change, e.g. "Undo Move Cutoff right") | Ctrl+Z |
| Redo | Ctrl+Y |

**Control**

| Command | Shortcut |
| --- | --- |
| Place parameter (on a knob, or a button for switches) | Ctrl+P, or Enter in the parameters list |
| Place parameter on a knob | Ctrl+K |
| Place parameter on a button | Ctrl+Shift+K |
| Edit control... | Ctrl+E, or Enter in the template controls list |
| Move left | Alt+Left |
| Move right | Alt+Right |
| Move to previous page | Alt+Page Up |
| Move to next page | Alt+Page Down |
| Switch between knob and button | Ctrl+B |
| Clear control | Delete or Backspace in the template controls list |

**Layout**

| Command | Shortcut |
| --- | --- |
| Automatic layout | Ctrl+L |
| Add page | Ctrl+Shift+N |
| Remove empty pages at the end | |
| MIDI channels... | Ctrl+Shift+H |
| Copy pages for another channel... | |
| Keyboard zones... | |
| Wheels, touch strip and pedals... | |
| Picture and MIDI output... | |

**Help**

| Command | Shortcut |
| --- | --- |
| Help for the current item | F1 |
| Keyboard shortcuts | Shift+F1 |
| About K-MIDI | |

The Control menu's commands act on the selected parameters or the selected template control wherever the focus
is, so on Windows you can, for example, press Alt+Right while in the parameters list. (On a Mac, the move
shortcuts work only in the template controls list: see [Using K-MIDI on a Mac](#using-k-midi-on-a-mac).)

## Help

F1 shows help for the control with the focus, wherever you are, including in the Edit control dialog:

- First, what the control is and how to use it. For the two lists, this starts with the selected item, e.g.
  "Page 1, knob 3, labelled Cutoff, sends CC 74. 0 to 127." or "Cutoff sends CC 74, 0 to 127. It is on page 1,
  knob 3."
- Then the group of controls it belongs to (the template settings, placing parameters, or arranging the template).
- Then the window or dialog as a whole.

The help is a web page in a window of its own, so your screen reader can read it in browse mode, with headings
for each part. Escape closes it and puts you back where you were, and Shift+F1 goes on to the list of keyboard
shortcuts. On Windows the page needs the Microsoft Edge WebView2 Runtime, which comes with Windows 11 and with
Microsoft Edge on Windows 10; without it, the same help is shown as text in a read-only text box.

Shift+F1 lists the keyboard shortcuts in the same way.

## Undo and redo

Every change to the template can be undone with Edit > Undo (Ctrl+Z) and redone with Edit > Redo (Ctrl+Y), as
many times as you like: placing, moving, switching, editing and clearing controls, adding and removing pages, the
automatic layout, and changing the template's name, MIDI channel or colour.

- The Undo and Redo menu items name the change they undo or redo, e.g. "Undo Move Cutoff right", and you hear the
  same when you use them.
- Undoing puts the selection in the template controls list back where it was before the change, without moving
  the focus. Redoing puts it where it was after the change.
- Typing in the template name field, or changing the MIDI channel a step at a time, counts as one change, so one
  undo takes back the whole name you typed. Ctrl+Z in the name field undoes through the template's history, not
  just the text in the field.
- Undoing back to the template as it was last saved (or opened) removes "(changed)" from the window's title, and
  you won't be asked to save it.
- Opening an instrument or a template starts a new history: you can't undo opening a file.
- With nothing to undo or redo, you hear "Nothing to undo." or "Nothing to redo."

## The automatic layout

The automatic layout is made when you open an instrument, or with Layout > Automatic layout.

**For a virtual instrument** (an Asp `.toml` with `[macros]`), only the macros are placed, each on the knob for
its encoder number: encoder 0 is page 1, knob 1; encoder 7 is page 1, knob 8; encoder 8 is page 2, knob 1; and so
on. Encoders without a macro are left empty, so gaps in the numbering stay as gaps. Macros that name an RPN or
NRPN are left out. This is how Asp puts a virtual instrument's macros on its encoders.

**For any other instrument**, every CC is placed in number order, switches on the buttons and everything else on
the knobs, filling page 1, then page 2, and so on. Left out are:

- RPNs and NRPNs, which templates can't send
- CC 0 and CC 32 (bank select)
- CC 6 and CC 38 (data entry) and CCs 98 to 101 (RPN and NRPN numbers)
- CCs whose names say they are unused, by the same rules as Asp: names starting with `***`, empty names, and
  names such as "Undefined", "Unused", "Not used", "Reserved", "Res", "None", "N/A", "-", "12 - Undefined" or
  "Something (unused)"

You can still place any of the left-out CCs yourself.

**For an instrument with presets but no CCs** (a REAPER bank file, say), program change buttons to step down and
up are put on page 1, buttons 1 and 2, and a knob that chooses any program on page 1, knob 1.

### Switches

A parameter is a switch, and goes on a button, if it has a range of 0 to 1, or its name contains (ignoring case)
"on/off", "off/on", "on-off", "switch", "sw", "toggle", "64-127=on" or "on=127". These are Asp's rules.

### Placed controls

A parameter placed on a control (by the automatic layout or by you) starts with:

- its name as the label
- its range, clamped to 0 to 127; 0 to 127 if the file gives none
- for a knob: its value shown as a whole number
- for a button with more than two named values: step through them, one press for each (see below)
- for any other button: toggle between the lowest and highest values if it is a switch, has 2 values or fewer, or
  has more than 32 values; otherwise step through its values one at a time, going back to the lowest after the
  highest. Buttons are Mint.

Named values often each start a band of the range, as in "0 = Off, 43 = 1/2, 85 = On". A button for such a
parameter starts at the first value and steps by the smallest amount that lands in each band in turn, then goes
back to the first: 0, 43, 86 for those three values, or 0, 22, 44, 66, 88, 110 for six values at 0, 21, 43, 64, 85
and 107.

### Program change

*Program change* is the first row of the parameters list for every instrument. It can be placed on as many
controls as you like:

- **Enter** or **Ctrl+P** places a pair of buttons, labelled "Program -" and "Program +", that step down and up
  through programs 0 to 127, going round at the ends.
- **Ctrl+K** places a knob, labelled "Program", that chooses any program from 0 to 127.
- **Ctrl+Shift+K** places one button that steps up.

Edit them to change the range of programs, or to make a button send one program (When pressed: Send one value).
The help for the row says how many controls it is on. When the instrument's presets are in one bank, their names
are the names of the program numbers.

### Bank select

A program change chooses a program from the bank the instrument is using. When the instrument file has banks with
numbers, the parameters list also has *Bank select*, which sends CC 0 or CC 32, or *Bank select MSB* (CC 0) and *Bank
select LSB* (CC 32) for an instrument that uses both. An instrument that lists those CCs itself keeps its own names for
them. Their values are named after the banks.

- **Enter**, **Ctrl+P** or **Ctrl+Shift+K** places a button that steps through the banks. If the bank numbers aren't
  evenly spaced, stepping would send numbers between them, so the button sends one bank's number instead: you hear
  which, and can edit it to choose another.
- **Ctrl+K** places a knob that covers the bank numbers.

Bank select can be on as many controls as you like, so you can make a button for each bank. The instrument changes
bank at the next program change, so place *Program change* as well. If the instrument uses both MSB and LSB, it needs
both set. The automatic layout doesn't place bank select.

### Notes

*Note*, the second row of the parameters list, is for buttons that play a note, for instruments that do
something when a note is played, such as a drum or a key switch. **Enter**, **Ctrl+P** or **Ctrl+Shift+K** places
a button labelled "Note C3" that plays middle C at velocity 100; edit it to choose the note and velocity. Notes
can be on as many buttons as you like, but only on buttons: Ctrl+K says so, and a note button can't be switched to
a knob.

If the instrument file names its notes, as those for drum machines often do, each named note has a row of its own at
the end of the parameters list, such as "Bass Drum", which sends "Note C1 (36)". Placing it makes a button with that
name that plays the note while it is held. When you open such an instrument, you hear how many named notes it has.
The names are also shown beside the notes in the Edit control dialog.

A note button's **When pressed** works as for other buttons: a toggle plays the note on one press and ends it on
the next, a held button plays it while it is held, and send once only starts it.

## Editing a control

Edit a control with Enter, Ctrl+E or a double click in the template controls list. At the top, the dialog says
what the control sends, e.g. "Sends CC 81 (LFO Shape). Values: 0 triangle, 1 saw", including the parameter's value
names if it has any.

For a **knob**:

- **Label**: the text the keyboard shows.
- **MIDI channel**: *The template's channel* (it follows the MIDI channel field), or a channel from 1 to 16 of the
  control's own.
- **When turned**:
  - *Send values from the lowest to the highest*: the usual way, where the knob's travel covers the range.
  - *Send changes (relative)* and *Send changes (relative offset)*: for instruments with endless knobs, which
    expect each movement as a change up or down, so the sound doesn't jump when you first turn the knob.
    Relative sends 1 for each step up and 127 for each step down; relative offset sends 65 up and 63 down. Use
    them only if the instrument's manual says it understands one of them.
- **Lowest value** and **Highest value** (0 to 127): the values it sends at each end of its travel, when it sends
  values.
- **Show value as**: how the keyboard shows the knob's value:
  - *Whole number*: the value sent, 0 to 127.
  - *Percent*: 0 to 100 percent.
  - *Whole number either side of the middle* (-64 to 63) and *Percent either side of the middle* (-100 to 100):
    counting from the middle of the range, for settings such as pan or detune.
  - *Percent either side of the middle, to 50*: -50 to 50 percent.
  - *Volume in decibels*: the value as a General MIDI volume, from silent through -12 dB to 0 dB.

  A knob from an opened template that is shown in a way K-MIDI doesn't know also has *As in the template*, which
  keeps it.
- **Step** (1 to 127): how much each movement changes the value, when the knob sends changes. Posted templates use
  1 for most knobs, and 4 or 32 for coarse ones.

For a **button**:

- **Label** and **MIDI channel**, as for a knob.
- **Note** and **Velocity** (1 to 127), for a note button: the note it plays, from "C-2, note 0" to "G8, note 127",
  with middle C as "C3, note 60, middle C", and how hard it is played.
- **When pressed**:
  - *Toggle between the lowest and highest values*: each press switches between them.
  - *Step through the values*: each press sends the next value.
  - *Send one value*: each press sends the value in Value sent.
  - *Send the highest value while held, the lowest when released*.
- **Lowest (off) value** and **Highest (on) value** (0 to 127): for a toggle, the values it sends when off and
  on; for a held button, when released and while held; for stepping, the range it steps through.
- **Value sent** (0 to 127): the value a button set to send one value sends.
- **Step** (-127 to 127, not 0): how far each press moves, when stepping. A positive step goes up from the lowest
  value; a negative step goes down from the highest.
- **Go back to the lowest value after the highest**: when stepping, whether it starts again at the other end.
- **Colour**: the button's colour: *The keyboard's default*, one of 17 colours, or *Black*, which seems to leave
  the button unlit.

Each setting is only available when it applies to what the button does. The lowest value can't be above the
highest, and the step can't be 0: OK says so and leaves the dialog open.

For a program change, the values are program numbers.

## Templates the program writes

A `.kmt` file is JSON text. K-MIDI writes it as Komplete Kontrol does: UTF-8, keys in alphabetical
order, 4-space indents, Windows (CRLF) line endings, and no line ending at the end of the file.

Each page has 8 knobs and 8 buttons:

- A **knob** sends its CC or program change on its channel with an absolute range (its lowest and highest values),
  or sends changes (`relative` or `relative_offset`, with a `step`), and shows its value in one of the six ways the Edit control dialog offers (`display_mode` `unipolar_int`,
  `unipolar_percent`, `bipolar_int`, `bipolar_percent`, `bipolar_percent_50` or `gm_volume_db`).
- A **button** sends its CC or program change or plays a note (`"note_on": {"midi_channel", "pitch",
  "velocity"}`), toggling between two values, stepping through a range, sending
  one value (`trigger`) or sending a value while held (`gate`), and has a colour.
- A program change is written as `"program_change": {"midi_channel": n}`, with the same behaviours as a CC. This
  was worked out from templates posted in the Native Instruments forum, such as the UDO Super 6 sample.
- A placed control's label is marked as a custom label.

**Empty controls** can't simply be left out of a page, so each is given a CC that the instrument doesn't use,
labelled "CC n" and not marked as a custom label, which is how Komplete Kontrol shows an unassigned control. That
way, touching an empty knob can't change one of the instrument's parameters. These CCs are taken in this order
from the CCs that MIDI leaves undefined: 14 to 31, 102 to 119, 85 to 90, 3 and 9, skipping any the instrument
names and any placed in the template. If the instrument uses all of those (the Groove Synthesis 3rd Wave uses
nearly every CC), any other CC it doesn't use is taken, except bank select, modulation, data entry, the pedals
(64 to 69) and the RPN and NRPN numbers. If none are left at all, the empty control is written as `null`, a
control with nothing assigned, as some of Komplete Kontrol's own templates have.

The rest of a **new template** is set as Komplete Kontrol sets it, until you change the wheels, touch strip and
pedals with Layout > Wheels, touch strip and pedals:

- Keys: the whole keyboard (or the zones set with Keyboard zones), no transposition, the template's colour, the
  keyboard's velocity curve, priority Plugin
- Mod wheel: CC 1, 0 to 127
- Pitch bend wheel: pitch bend, 0 to 16383
- Touch strip: CC 5, 0 to 127
- Expression pedal: CC 11, 0 to 127
- Sustain pedal: CC 64 on the tip and CC 65 on the ring
- The two assignable pedal inputs: unassigned
- The template name is shown, the template has no picture, and it sends from the MIDI connection set on the
  keyboard (until you change these with Layout > Picture and MIDI output)

The wheels, pedals and touch strip send on the template's MIDI channel unless you give them channels of their
own, and so do keyboard zones that use the template's channel.

## Opening an existing template

File > Open template (Ctrl+Shift+O) opens a `.kmt` file, made by K-MIDI or by Komplete Kontrol, so you can
rearrange it and save it again.

- Its name, colour, pages and keyboard zones are read in. Up to 8 knobs and 8 buttons are read from each page.
- Its MIDI channel is the one most of its controls send on (or the first keyboard zone's, if it has no controls).
  Controls and zones on other channels keep their own channels. The wheels, pedals and touch strip keep their
  channels too, and follow the MIDI channel field only if they were on the template's channel.
- Controls with Komplete Kontrol's own "CC n" labels (not custom labels, and naming the CC they send) are read as
  empty, but they still send that CC: the list shows them as, for example, "Empty (sends CC 116, as in the
  template)", and they are saved unchanged until you place something there. If you place a parameter that sends
  the same CC on the same channel, the empty control is given a spare CC instead. Spaces the template leaves
  blank (`null` in the file) are also empty, and are saved blank.
- Page names, and pages with fewer than 8 knobs or buttons, are kept.
- Controls K-MIDI can't edit, such as a button that sends pitch bend or a knob that plays a note, are kept
  exactly as they are. They show as "Kept from the template" and can be moved or cleared, but not edited or
  switched between knob and button.
- Whether each label is a custom label is kept, until you edit the label.
- Its settings for the wheels, pedals and touch strip, its picture, and anything else in the file are kept as they
  are when you save it. Only the name, colour, pages, keyboard zones and MIDI channels are changed, and only what
  you change: opening a template and saving it again writes the same settings. This was checked with the 91
  templates posted in the Native Instruments forum's template sharing thread.

To place more of an instrument's parameters on a template, **open the instrument first, then the template**:
opening an instrument replaces the template with an automatic layout, but opening a template keeps the instrument
that is open. With the instrument open, the template controls list shows the parameter names of the CCs the
template sends, and the parameters list shows where each is placed.

## Instruments with two parts

Some instruments play two sounds at once on two MIDI channels: a bi-timbral synth such as the UDO Super Gemini,
or two layers or parts of a workstation. K-MIDI can give each control its own channel, and split the keyboard
between channels.

- **Edit a control** and set its MIDI channel to reach the other part.
- **Layout > Copy pages for another channel** adds copies of pages after the last page, with every control set to
  the channel you choose (it starts at the channel after the template's). Lay out one part, copy its pages for
  the other part, then edit the copies' labels so the keyboard's display says which part each is for.
- **Layout > Keyboard zones** splits the keyboard into zones: see [Keyboard zones](#keyboard-zones). To split it
  between two parts, choose the zone and press Split this zone: the keys from middle C up go to the next channel.

A Kontrol S MK3 template can't play two channels from the same key, so to layer two sounds use the instrument's
own layer or dual mode, playing it on one channel.

The wheels, pedals and touch strip can each have a channel of their own (see
[Wheels, touch strip and pedals](#wheels-touch-strip-and-pedals)), but not one for each zone.

## MIDI channels

Layout > MIDI channels (Ctrl+Shift+H) changes the channels a template sends on, all at once. Use it when an
instrument listens on other channels than the template's: for example, the UDO Super Gemini templates use
channels 1 and 2, and if your Super Gemini is set to 5 and 6, move channel 1 to 5 and channel 2 to 6.

The dialog has a list for each channel the template uses, labelled with what sends on it, e.g. "Channel 2, 40
controls on pages 6 to 10 and keys C3 to G8, moves to:". The template's own channel says so, and mentions the
wheels, pedals or touch strip if they send on it. Choose the channel each one moves to and press OK. Everything on
a channel moves together: its controls (including ones K-MIDI keeps but can't edit), its keyboard zones, the
template's channel, and the wheels, pedals and touch strip. Channels can be swapped in one go. If two channels
would end up on the same one, you are asked first, as their parts would then play and be edited together.
Afterwards you hear what moved, and Undo takes it all back.

Changing the template's channel at the top of the window is different: only what follows the template's channel
moves, and controls and zones with a channel of their own stay where they are.

## Keyboard zones

Layout > Keyboard zones sets the keyboard's zones. Each zone is a range of keys next to each other, counting up
from the lowest key, with its own settings. The **Zone** list (Alt+Z) chooses a zone, and its settings are shown
below. Each item sums up the zone, e.g. "Zone 2: C3 to G8, channel 2, transposed down 12", and changes are kept as
you move between zones. OK saves them all, Undo takes them back, and you hear the zones afterwards, e.g. "The
keyboard has 2 zones: C-2 to B2 on channel 1, C3 to G8 on channel 2."

- **Highest key** (Alt+K): the zone's top key, named as Komplete Kontrol names notes, with middle C (note 60) as C3; the
  next zone starts at the key above. The last zone always ends at the top key, and the next zone must keep at
  least one key: OK says so otherwise.
- **MIDI channel**: the template's channel, or another one.
- **Transpose (semitones)**: -127 to 127; 12 is an octave.
- **Colour**: *The template's colour* (as in a new template), *The keyboard's default*, or one of the colours.
- **Velocity curve**: *The keyboard's setting*, or Soft 1 to 3, Linear, or Hard 1 to 3.
- **Priority**: matters only when the keyboard is controlling a Komplete Kontrol or Kontakt instrument, not in
  MIDI mode. *Plugin* (as in new zones) lets the instrument take the zone's keys; *Keyzone* keeps the zone's own
  channel, for example to play a hardware synth from one zone and the instrument from another. Native Instruments
  says the instrument must also listen only to its own channel; Komplete Kontrol on its own listens to all of
  them, so it needs a DAW that filters channels.
- **Turn this zone off**: its keys send nothing.
- **Split this zone** (Alt+S) divides the zone in two, at middle C if that is inside it, otherwise in the middle.
  The new upper zone has the same settings, on the next channel.
- **Join with the next zone** (Alt+J) joins the zone with the one above it.

Zones from an opened template, however many, are kept until you change them, with any settings K-MIDI doesn't
know.

## Wheels, touch strip and pedals

Layout > Wheels, touch strip and pedals sets what these send while the template is in use. The **Controller**
list (Alt+O) chooses one of them, and its settings are shown below. Each item of the list sums up the
controller's settings, e.g. "Modulation wheel: CC 1 on channel 1 (the template's), 0 to 127", and changes are
kept as you move between them. OK saves them all, and Undo takes them back.

- **Pedal works as** (pedals only): *Off*; *Continuous*, for a pedal that moves through a range, such as an
  expression pedal; or *Switch*, for a pedal that is pressed or not, such as a sustain pedal.
- **Sends** (wheels and touch strip only): *A CC* or *Pitch bend*. Changing it sets the range to the whole range,
  0 to 127 for a CC or 0 to 16383 for pitch bend.
- **CC number** and **MIDI channel**: what it sends, on the template's channel or one of its own. For a switch
  pedal these are for the tip of its plug, and are named *Tip CC number* and *Tip MIDI channel*.
- **Ring CC number** and **Ring MIDI channel** (switch pedals only): what the ring of the plug sends, for double
  footswitches.
- **Lowest value** and **Highest value**: the values at each end of the travel; for a switch pedal, the values
  sent when it is released and pressed.
- **Reverse the pedal** and **Swap tip and ring** (continuous pedals only), for pedals that work or are wired the
  other way round from the one the keyboard expects.

A controller that an opened template sets up in a way K-MIDI doesn't know is listed as "kept as in the template"
and can't be changed. Only the controllers you change are rewritten.

## Picture and MIDI output

Layout > Picture and MIDI output sets:

- **Picture** (Alt+U): a read-only box saying whether the template has a picture, e.g. "PNG, 1280 by 212 pixels"
  or "None". Komplete Kontrol shows the picture on the keyboard's displays.
- **Choose picture** (Alt+P) chooses a PNG, JPEG or WebP file, which is stored in the template. Komplete Kontrol
  expects 1280 by 212 pixels; a picture of another size can be used after a question, but is stretched to fit.
  **Remove picture** (Alt+R) removes it.
- **Hide the template name over the picture** (Alt+H), for a picture that shows the name itself.
- **Send MIDI from** (Alt+M): *The keyboard's setting*, *USB*, *The MIDI socket*, or *Both USB and the
  MIDI socket*.

OK saves the changes, and Undo takes them back. A template opened from a `.kmt` file keeps its picture and these
settings until you change them.

## Finished templates

`templates/` holds templates made with K-MIDI, ready to import into Komplete Kontrol: two for the UDO Super Gemini,
one for the Moog Voyager, two for the Groove Synthesis 3rd Wave, two for the ASM Hydrasynth Deluxe, one for the Moog Taurus 3, two for the DSI Prophet '08, and one each for the Boss
DR-880, the Eventide Blackhole pedal, and the Roland JP-08, JX-03 and SE-02.

### UDO Super Gemini

- **UDO Super Gemini.kmt**: the whole keyboard plays on channel 1.
- **UDO Super Gemini Split.kmt**: the same controls, with the keys up to B2 on channel 1 (the lower part) and from
  C3 up on channel 2 (the upper part).

Both have 12 pages. Labels start with "U" for the upper layer and "L" for the lower layer, so the keyboard's
display says which layer a control is for:

- Pages 1 and 2, the performance, on channel 1: buttons "Perf -" and "Perf +" step down and up through the
  performances of group A (program changes 0 to 63, as group B has been reported not to respond to program
  changes), a knob "Perf" (page 2, knob 5) chooses any of them, and the performance settings: tempo, portamento,
  detune, LFO 2, the layer and oscillator selectors, octave and bender amounts. Page 2 also has "U Level" and "L
  Level" (knobs 6 and 7), each layer's level, to balance a dual or split performance, and Perf - and Perf + again
  beside the Perf knob.
- Pages 3 to 7, the upper layer, on channel 2: oscillators; filter and amplifier with the voice settings;
  envelopes, LFO 1 shape, chorus, delay freeze and manual mode; LFO 1, holds and the arpeggiator; delay and
  output.
- Pages 8 to 12, the lower layer, on channel 1, laid out the same way as the upper layer.

Selectors with named settings (waveforms, ranges, modes) are buttons that step through the settings, one press
for each. Manual mode is a button that sends 64. Settings centred on the middle of their range show their value
either side of the middle: the detunes, DDS 2 tune, oscillator mix and pan as -64 to 63, and the modulation amount
as -100 to 100 percent, as the synth's manual describes it. In the split template, the lower part's keys are mint,
like the lower layer's buttons, and the upper part's keys red, like the upper layer's. The parameters and their settings are from the Asp instrument
definition `UDO/UDO Super Gemini.toml`, written from UDO's manual, and the page grouping follows the synth's front
panel.

**Not yet tried on a Super Gemini.** The lower layer on channel 1 and the upper on channel 2 is how the synth
behaves according to a Super Gemini owner, though the manual says the opposite (the base channel is the upper
layer). The channels, and whether the synth's dual mode layers both sounds from notes on channel 1, need checking
on the hardware. The performance settings are sent on channel 1, the base channel.

### Moog Voyager

**Moog Voyager.kmt** has four pages on channel 1, laid out like the Voyager's front panel:

- Page 1, oscillators (blue buttons): the three waveforms, the frequencies of oscillators 2 and 3, and glide rate;
  buttons step through each oscillator's octave (32 to 1 foot) and switch sync, FM, oscillator 3's keyboard
  control and frequency range, and glide.
- Page 2, mixer and filter (orange): the levels of the three oscillators, noise and the external input, cutoff,
  spacing and resonance; buttons switch each source on or off and change the filter mode.
- Page 3, envelopes (green): attack, decay, sustain and release of the filter and volume envelopes; buttons for
  the envelope gate and release switches.
- Page 4, modulation and output (purple): LFO rate, the mod wheel and pedal bus amounts, the filter's keyboard
  and envelope amounts, master volume, and a "Preset" knob that chooses a preset in the current bank; buttons step
  through the source, destination and shaping of each bus, and the LFO sync mode.

"Preset -" and "Preset +" (white, buttons 7 and 8 on pages 2 and 3) step through the presets of the current bank.
The oscillator 2 and 3 frequencies (±7 semitones), filter spacing and amount to filter are centred, so they show
values either side of the middle.

The controllers and the switch settings are from the MIDI chart in the Voyager's manual, written up as
**Moog Voyager.toml** in the same folder, which K-MIDI can open to make your own layout. The Voyager's knobs
send 14-bit values in two controllers; the template sends the first (the MSB), so each knob has 128 steps rather
than the panel's finer ones. The manual doesn't say which value of the oscillator 3 frequency switch is Lo;
the template assumes 0, and the button's label says Lo/Hi. The chart repeats the bus source settings for the
pedal destination, which looks like a misprint; the template uses the destinations the manual describes for
both buses. **Not yet tried on a Voyager.** Bank select isn't sent, so the preset buttons stay in the bank chosen
on the Voyager.

### Groove Synthesis 3rd Wave

The 3rd Wave is 4-part multitimbral, and its whole front panel takes 9 pages for one part, so there are two
templates. Both use the 24-voice keyboard's CCs (the desktop modules map some differently) and the Asp
instrument definition `Groove Synthesis/Groove Synthesis 3rd Wave.toml`, from the MIDI CC + SysEx spec v2.0.
Set the global "MIDI param receive" to CC (or CC+NRPN).

**Groove Synthesis 3rd Wave.kmt**: the front panel on channel 1. As on the synth, the knobs edit the part or parts
selected for editing, and the keys play the program with its own layers and splits.

- Page 1, oscillators 1 and 2 (blue): pitch, fine, wavetable and wave offset of each; buttons Part 1 to 4 (each
  press is like pressing the panel's part button), Multi Mode, Wave Flow, Unison and Hold.
- Page 2, oscillator 3 and levels (blue): oscillator 3, the three oscillator levels and volume; buttons
  Program - and Program + step through the current bank's programs (0 to 99).
- Page 3, wave envelope (cyan): the three times and three positions, and the Wave Surfer; buttons for the wave
  envelope and each oscillator's use of it, the 4-6 trigger and Surfer Reset.
- Page 4, filters (orange): the low-pass filter's cutoff, resonance, envelope amount and velocity, and the
  state-variable filter's mode, cutoff, resonance and envelope amount; a Bandpass button.
- Page 5, filter and amp envelopes (green).
- Page 6, LFOs (purple): rate, amount, destination and delay of the selected LFO; buttons LFO 1 to 4 select one,
  as on the panel, and LFO Shape steps through the shapes.
- Page 7, envelopes 3 and 4 (lime): the four stages, destination, amount and velocity of the selected envelope;
  buttons Env 3 and Env 4 select one.
- Page 8, effects (magenta): mix and three parameters for each effect; buttons for on, clock sync and stepping
  through the types.
- Page 9, arpeggiator, sequencer and more (yellow): tempo, swing, quantize, low-pass saturation, state-variable
  velocity, unison detune and pan spread; buttons for the arpeggiator (on, mode, range) and the sequencer's play
  and record.

**Groove Synthesis 3rd Wave Multitimbral.kmt**: for the synth's global "MIDI multitimbral mode", with parts 1 to 4
on channels 1 to 4 (set "MIDI multitimbral ch part 1" to 4 to match, and use a program with all four parts on).
Three pages for each part, labelled P1 to P4 and coloured red, blue, green and yellow:

- Oscillators: the three wavetables and wave offsets, the Wave Surfer and volume; buttons for the wave envelope,
  Wave Flow, Unison, Hold, the arpeggiator and the two effects.
- Filters: low-pass cutoff, resonance, envelope amount and saturation; state-variable mode, cutoff, resonance and
  envelope amount; a Bandpass button.
- Envelopes: the filter and amp envelopes; buttons step through each effect's types.

The keys are split at middle C: the lower keys (red) play part 1 and the upper keys (blue) part 2.

In both, the fine tunings, envelope amounts and Wave Surfer show values either side of the middle, and LFO amount
-100 to 100 percent. **Not yet tried on a 3rd Wave.** To check: that each part responds to CCs on its own
channel in multitimbral mode; that the LFO, envelope 3/4 and part buttons select as the panel's buttons do (they
send 127 while held and 0 when let go); and that the on/off buttons (Unison, Hold, the effects and so on) set
their state from the value sent (127 on, 0 off) rather than switching on each press.

### ASM Hydrasynth Deluxe

The Deluxe plays two patches at once in Multi mode (Upper and Lower). Its parameters with CCs take 14 pages for
one part, so there are two templates, from the Asp instrument definition `ASM/ASM Hydrasynth Deluxe.toml`. Set
"Param TX/RX" (MIDI: Page 7) to CC.

**ASM Hydrasynth Deluxe.kmt**: every parameter that has a CC, on channel 1, the Global channel. In Single mode it
edits the patch; in Multi mode with "MIDITxRx" set to Separate, controls on the Global channel edit both parts.

- Page 1, macros 1 to 8 (cyan); buttons Patch - and Patch + step through the current bank, and Glide.
- Pages 2 and 3, oscillators and mixer (blue): each oscillator's WaveScan, cents, volume and pan, then noise and
  ring modulator volume and pan, and RM12 depth.
- Pages 4 and 5, mutators (purple): ratio, depth and dry/wet of mutators 1 to 4, detune, stereo width, glide time
  and master volume.
- Pages 6 and 7, filters (orange): cutoff, resonance, drive or morph and envelope 1 amount of each filter, then
  keytrack, LFO 1 amount and Vel Env of each, and the amp's LFO 2 amount.
- Pages 8 to 10, envelopes (green): attack, decay, sustain and release of envelopes 1 to 5, and the free-run rates
  of the oscillators and noise.
- Page 11, LFOs (yellow): rate and gain of LFOs 1 to 4.
- Pages 12 and 13, effects (magenta): LFO 5, the pre- and post-effects' mix and first two parameters, delay and
  reverb, and the ring modulator's free-run rate.
- Page 14, arpeggiator (red): division, gate, mode, ratchet, chance, octave and length.

**ASM Hydrasynth Deluxe Multi.kmt**: for Multi mode with "MIDITxRx" set to Separate and the default channels:
Upper on channel 3 (labels starting "U", red) and Lower on channel 2 ("L", mint). Seven pages for each part:
macros (and a Glide button), oscillators and mixer, mutators, filters, envelopes 1 and 2, LFOs 1 and 2 with glide
time and width, and effects with volume. The keys are split at middle C: the lower keys (mint) play the Lower part
on channel 2 and the upper keys (red) the Upper part on channel 3, since in Multi mode notes must arrive on the
parts' own channels. A Dual (layered) Multi can't be played from both halves at once this way, as Komplete
Kontrol zones can't overlap.

In both, pans, oscillator cents, keytrack and the filters' envelope 1 amount, LFO 1 amount and Vel Env show values
either side of the middle. The Hydrasynth uses almost every CC, so empty controls send CC 2 and 4, which it doesn't
list. **Not yet tried on a Hydrasynth.**

### Moog Taurus 3

**Moog Taurus 3.kmt** has three pages on channel 1:

- Page 1, oscillators and volume envelope (orange): Osc B frequency and beat, mix, glide, the volume envelope's
  attack, decay and sustain, and volume; buttons step through the octave (Lo, Med, Hi) and switch glide, decay
  and octave as the footswitches do.
- Page 2, filter and LFO (blue): cutoff, resonance, envelope amount, the filter envelope's attack and decay, LFO
  rate and its filter and pitch amounts; buttons step through the LFO wave and sync mode.
- Page 3, arpeggiator (green): arpeggiator rate and the mod wheel amount; buttons for the arpeggiator's on/off,
  latch, order, pattern and octave range.

"Preset -" and "Preset +" (white, buttons 7 and 8 on every page) step through presets A1 to M4 (programs 0 to 51).
Osc B frequency (about ±1 octave) and beat (±50 cents) show values either side of the middle.

Asp's Taurus 3 definition is a copy of its Voyager one, so the controllers and switch settings are from the MIDI
chart in the Taurus 3 manual, written up as **Moog Taurus 3.toml** in the same folder. The chart gives each
switch setting as the top of its band (octave: 42 Lo, 85 Med, 127 Hi); the buttons send the lowest value of each
band. Knobs send the first of their two controllers (the MSB), which the manual says to use alone for 7-bit
control. **Not yet tried on a Taurus 3.**

### DSI Prophet '08

**DSI Prophet 08.kmt** has five pages on channel 1, with every control the Prophet '08 has a CC for: oscillators
(with Program - and Program + buttons), mixer and filter, filter envelope with VCA level, pan spread and BPM, amp
envelope with clock divide, and envelope 3. The fine tunings and the filter and envelope 3 amounts show values
either side of the middle. The Prophet's LFOs, modulation and switches have only NRPNs, which templates can't
send, and its CCs control layer A only. Set the Global "MIDI Parameter Receive" to All or CC.

**DSI Prophet 08 Multi.kmt** is for the Global "MultiMode" setting, which makes the Prophet '08 bi-timbral: voices 1
to 4 follow the base channel and voices 5 to 8 the next one up, each playing layer A of its own program. It has the
same five pages for each part: part 1 on channel 1 (labels starting "P1", red) and part 2 on channel 2 ("P2",
blue), each with its own Program - and Program + buttons, since each part needs its own program change. The keys
are split at middle C: the lower keys (red) play part 1 and the upper keys (blue) part 2.

The controllers are from the Asp instrument definition `Sequential/DSI_Prophet08.toml`. **Not yet tried on a
Prophet '08.**

### Boss DR-880

**Boss DR-880.kmt** uses the DR-880's factory channels: 10 for the drum part and 2 for the bass part.

- Page 1 (red): knobs Drum Volume (channel 10), Bass Volume (channel 2) and Kit (kits 1 to 100); buttons Kit - and
  Kit +, and User Kits, which chooses the user kits instead of the preset kits from the next kit change. The
  volume knobs need "Rx MIDI Vol" (EDIT: MIDI: SETTING) turned on.
- Pages 2 to 10: a button for each of the 60 pads, eight to a page, labelled by pad bank and pad ("D1 Pad 1" is
  pad 1 of pad bank DRUM 1); red for DRUM 1, blue for DRUM 2 and green for DRUM 3. Each plays its pad's note
  while held, whatever pad bank the DR-880 has selected.
- The keys below middle C (blue) play the bass part on channel 2. The keys from middle C (red) play the drums on
  channel 10, two octaves down, so the pads' notes (36 to 97) fall on the keys.

The DR-880 responds to no other controllers, so the knobs left empty send CCs it ignores. The pad notes are from
the Asp instrument definition `BOSS/Boss DR880.toml`. **Not yet tried on a DR-880.**

### Eventide Blackhole

**Eventide Blackhole.kmt** has two pages on channel 1. The pedal receives every channel unless you change it.

- Page 1: knobs Mix, Gravity, Feedback, Size, Lo, Hi, Out Level and Preset (presets 1 to 127); buttons Active (off is
  bypass), Freeze and Tap Tempo. Lo, Hi and Out Level are neutral at the middle, so they show values either side of it.
- Page 2: the other secondary parameters, Delay, Q, Depth and Rate, and Exp Pedal, which moves whatever the pedal's
  expression pedal is set up to change.

Both pages have "Preset -" and "Preset +" (buttons 7 and 8), through presets 1 to 127. Don't use them while the
Blackhole is in save mode: a program change then saves over that preset.

The controllers are from the pedal's Quick Reference Guide, written up as **Eventide Blackhole.toml** in the same
folder. The guide gives no value for tap tempo, so the template sends 127. **Not yet tried on a Blackhole.**

### Roland JP-08

**Roland JP-08.kmt** has four pages on channel 1:

- Page 1, LFO and oscillators (blue buttons): LFO rate and delay, the modulation amounts, PWM, cross modulation, and
  VCO-2's range and tune; buttons step through the waves, VCO-1's range and the modulation routings, and switch sync.
- Page 2, mixer, filter and amplifier (orange): VCO mix, high-pass cutoff, cutoff, resonance, modulation amounts, key
  follow and level; buttons for the filter slope, the filter's envelope and the amplifier's LFO amount.
- Page 3, envelopes (green): attack, decay, sustain and release of both; buttons for envelope 1's polarity and key
  follow.
- Page 4, settings (purple): portamento time, delay level, time and feedback, bend range (0 to 12 semitones) and a
  Patch knob; buttons Portamento, Poly, Solo, Unison, Chorus (off and three settings) and Dual.

"Patch -" and "Patch +" (white, buttons 7 and 8 on pages 2 to 4) step through the 64 patches. In Dual mode the JP-08
receives the Lower part on the next channel up; use Layout > Copy pages for another channel for a part 2.

The controllers and their switch settings are from a list of the JP-08's MIDI controllers in "A User's Guide To The
Roland JP-08", written up as **Roland JP-08.toml** in the same folder. The JP-08 needs firmware 1.10 or later. Chorus is
undocumented by Roland. The panel's dual switch also sends CC 81 (current part) when turned off, which the
template's doesn't. **Not yet tried on a JP-08.**

### Roland JX-03

**Roland JX-03.kmt** has five pages on channel 1:

- Page 1, LFO and DCO-1: LFO rate, delay and wave, the DCOs' LFO depth, and DCO-1's range, wave and modulation switches.
- Page 2, DCO-2: range, wave, tune, fine tune, cross modulation and modulation switches, and the DCOs' envelope depth.
- Page 3, mixer and filter: mix, high-pass cutoff, cutoff, resonance, modulation depths, pitch follow and envelope
  polarity.
- Page 4, envelope and amplifier: attack, decay, sustain, release, amplifier mode and level, the DCOs' envelope polarity,
  and chorus.
- Page 5, settings: delay level, time and feedback, portamento time, assign mode, bend range and a Patch knob; a button
  for portamento.

"Patch -" and "Patch +" (buttons 7 and 8 on every page) step through the 48 patches. The JX-03 needs firmware 1.10 or later.

**The switches are on knobs.** Roland gives the CC number of each switch, such as DCO-1 Range, but not the values that
choose its settings. A knob from 0 to 127 covers whatever the values are, though the settings may all be close to its
lowest end. Once the values are known, Ctrl+B changes such a knob to a button, and Enter sets its values.

The controllers are from the Asp instrument definition `Roland/Boutique/Roland JX-03.toml`, which follows Roland's MIDI
Implementation Chart version 1.01. **Not yet tried on a JX-03.**

### Roland SE-02

**Roland SE-02.kmt** has seven pages on channel 1:

- Page 1, oscillators: range and wave of each, and the tuning of oscillators 2 and 3; buttons for sync and oscillator 3's
  keyboard control.
- Page 2, mixer and cross modulation: the levels of the oscillators, noise and feedback, and the three XMOD amounts.
- Page 3, filter: cutoff, emphasis, contour, attack, decay, sustain, the envelope's effect on oscillator 2, and normal or
  invert; buttons for the two key track switches and multiple triggering.
- Page 4, amplifier and glide: attack, decay, sustain, the release switch, gate or LFO, patch volume, glide and glide type.
- Page 5, LFOs: rate, wave, amounts, mode and sync, and the pulse width LFO's rate and depth.
- Page 6, performance: what the mod wheel and aftertouch do, and the bend range.
- Page 7, delay and settings: delay time, regeneration and amount, contour depth, octave, transpose, volume and a Patch
  knob; a button for transpose.

Every page has Bank, "Patch -" and "Patch +" (buttons 6 to 8). Bank steps through A, B, C, User and D; the bank changes
when you next press a patch button. Bank D needs firmware 1.10 or later.

As on the JX-03, switches whose CC values aren't known are on knobs from 0 to 127. The switches on buttons send 0 and 127.

The controllers are written up as **Roland SE-02.toml** in the same folder, from Roland's MIDI Implementation Chart and
the tests on an SE-02 recorded by the [se02-mcp](https://github.com/cafeTechne/se02-mcp) project. **Not yet tried on an
SE-02 with this template.**

## Instrument file formats

### Cakewalk instrument definitions (.ins)

K-MIDI reads `.ins` files as Asp does:

- Sections start with a line such as `.Controller Names`, and lists within them with `[List Name]`. Lines that
  start with `;` are comments.
- The instrument chosen from `.Instrument Definitions` names its lists with `Control=`, `RPN=` and `NRPN=`. A list
  can be `BasedOn=` another, whose entries it adds to or replaces.
- CC numbers above 127 are ignored.
- Presets come from `Patch[bank]=` (and `Patch[*]=` for any bank), with `BankSelMethod=` saying how banks are
  selected, including Cakewalk's built-in `0..127` and `1..128` lists. An instrument with no `Patch` entries uses
  the patch names list with its own name, as General MIDI does.
- Note names come from the list `Key[*,*]=` names, for every bank and preset. Lists for one bank or preset aren't read.
- A file that isn't valid UTF-8 is read as Windows-1252, as older `.ins` files are.

When you open an `.ins` file, only that file is read, so a list it takes from another `.ins` file isn't found.
When looking for the instrument a virtual instrument is based on, all the `.ins` files searched are read together,
so their lists can come from each other.

### Asp instruments (.toml)

From an Asp `.toml` file, K-MIDI reads:

- `[instrument]`: `name`, `based_on` (see below) and `bank_select`
- `[controllers]`, `[rpns]` and `[nrpns]`: each entry is either a name (`74 = "Cutoff"`) or a table with a `name`
  and optionally a `range = [minimum, maximum]` and `values`, which is a table of value names or the name of a
  table in `[value_lists]`. `default` is ignored. CC numbers outside 0 to 127 are ignored.
- `[value_lists]`
- `[presets]` and `[[banks]]` (with `number`, `name` and `presets`)
- `[notes]`: names of notes 0 to 127 (`36 = "Bass Drum"`)

Other tables, such as `[cv]` and the note names of a single preset (`[preset_notes]`), are ignored. A file with a syntax error, a parameter without a name, a
range whose minimum is above its maximum, or `values` naming a missing value list can't be opened, and the message
says which line or entry is wrong.

#### Virtual instruments

A virtual instrument has `based_on` in `[instrument]`, naming the instrument it copies, and a `[macros]` table
naming the parameters to put on the encoders (`0 = "Cutoff"`). When you open one, K-MIDI finds the
instrument it is based on by name (ignoring case and surrounding spaces) by searching, including subfolders:

1. if the file is in an Asp checkout (a folder above it has `data/instruments` or `config/instruments`), the
   checkout's `config/instruments` and `data/instruments` folders
2. the file's own folder

`.toml` instruments are searched before `.ins` instruments, as Asp prefers them. A virtual instrument can be based
on another virtual instrument. If the instrument isn't found, you are asked to choose the file that defines it.

Macros are matched to the base instrument's parameters by name, ignoring case and surrounding spaces. A message
lists any macros that name parameters the instrument doesn't have; those are left out.

### REAPER bank files (.reabank)

```
// A comment
5 Preset before any bank
Bank 0 1 Factory B
0 Init Patch
1 Big Pad
Bank * * Any bank
127 Last
```

`Bank <MSB> <LSB> <name>` starts a bank, and each following `<program> <name>` line is a preset in it. `*` (or
anything that isn't a number from 0 to 127) means no bank select value. Lines starting with `//` are comments. The
instrument is named after the file.

Because these files name no controllers, opening one tells you how many presets it names and that there is
nothing to put on the knobs.

## Screen reader support

- All the controls are native controls (standard Windows controls, or AppKit controls on a Mac) with visible
  labels. The two lists are named "Parameters" and "Template controls". Each field is also given its label as
  its accessible name, as VoiceOver doesn't name a field from the label beside it.
- After moving, switching, editing or clearing a control, the selection and focus follow it, so your screen
  reader reads it in its new place.
- Messages that don't move the focus, such as where a parameter was placed or "Already the first control", are
  spoken and shown in the status bar. On Windows they are UI Automation notifications, which NVDA, Narrator and
  recent versions of JAWS speak; on a Mac they are VoiceOver announcements.
- Each list row holds everything about one control in its columns, e.g. "Page 1, knob 3", "Cutoff", "CC 74",
  "0 to 127", so a screen reader set to read list columns reads the whole control.
- The access keys on the window (Alt+N, Alt+I, Alt+O, Alt+P, Alt+K, Alt+U, Alt+T, Alt+V, Alt+R, Alt+S, Alt+D,
  Alt+A) don't clash with the menus (Alt+F, Alt+E, Alt+C, Alt+L, Alt+H).
- Errors and questions use standard message boxes.

## Using K-MIDI on a Mac

On a Mac, Ctrl in the shortcuts is Command and Alt is Option (Help > Keyboard shortcuts shows them that way), and
redo is Command+Shift+Z.

These are the changes made for VoiceOver:

- **The lists are native tables.** On Windows the lists are Windows list views. wxWidgets draws its list view
  itself on macOS, which VoiceOver can't read, so on a Mac the lists are wxDataViewCtrl tables, which are native
  AppKit tables that VoiceOver reads row by row.
- **Every field has an accessible name.** VoiceOver doesn't name a field from the label beside it, so the template
  name, MIDI channel and colour fields, and every field in the Edit control dialog, are named explicitly. Number
  fields are made of a text field and a stepper, and both parts are named.
- **Messages are VoiceOver announcements**, so you hear where a parameter was placed, what was undone, and so on.
- **The move keys are handled by the template controls list itself**, not by the menu. Option+Left/Right and
  Option+Page Up/Down move the selected control when the template controls list has the focus. They aren't menu
  shortcuts on a Mac, because Option+Left/Right move by word in a text field and a menu shortcut would take them
  from the template name field. The commands are still in the Control menu, without shortcuts.
- **Enter and Delete are handled by the lists too**, as Mac tables don't send the "activated" event that Windows
  list views send for Enter. Enter places a parameter or edits a control; Delete clears a control.

Other things to know on a Mac:

- Turn on keyboard navigation (System Settings > Keyboard > Keyboard navigation) so that Tab moves to the lists
  and buttons as well as the text fields.
- F1 and Shift+F1 may need the Fn key. Both are also in the Help menu.
- Exit and About K-MIDI are in the K-MIDI application menu, where macOS puts them.

**What has been checked:** the Mac list code (wxDataViewCtrl) builds and works on Windows, using the CMake option
`KMIDI_TABLE_USE_DATAVIEW=ON`: moving controls, undoing and redoing, and saving templates. The VoiceOver code
(`Announce_mac.mm`) follows code already used with VoiceOver in another wxWidgets program.

K-MIDI builds on macOS and its tests pass there, for both Apple Silicon and Intel: GitHub Actions checks this on
every push (see [Making the Mac app](#making-the-mac-app)).

**What hasn't been checked:** K-MIDI hasn't been used on a Mac or with VoiceOver. When it is, check that
VoiceOver reads the lists' rows, the fields' names and the announcements, and that Option+Left/Right move a
control in the template controls list.

## Limitations and things not yet known

- **Kontrol S MK3 only.** The Kontrol S MK2 stores MIDI templates differently (all in one settings file) and
  isn't supported.
- **CCs, program changes and notes only.** Kontrol S MK3 templates can't send RPNs or NRPNs (Native Instruments staff
  have said NRPN isn't supported), so those parameters are listed but can't be placed. A control sends one
  message, so bank select needs a control of its own (see [Bank select](#bank-select)).
- **Program changes are untested in Komplete Kontrol.** Their format was worked out from templates other people
  posted, not checked by loading a template K-MIDI wrote.
- **Notes and relative knobs are untested.** Few posted templates use them, so what a note button's toggle
  setting does, and which of the two relative modes an instrument expects, haven't been checked on a keyboard.
- **Label length.** The keyboard's displays may shorten long labels. K-MIDI doesn't limit their length,
  so edit any that are too long.
- Switching a control between knob and button resets its range and behaviour.
- Opening an instrument replaces the open template with an automatic layout.
- The Mac version builds and passes its tests, but hasn't been tried on a Mac or with VoiceOver yet (see
  [Using K-MIDI on a Mac](#using-k-midi-on-a-mac)).

## Source code

```
src/core/            the template logic, with no user interface
  Instrument.*       instruments, parameters and presets; Asp's switch and unused-name rules; reading text files
  InsLoader.*        Cakewalk .ins files
  TomlLoader.*       Asp .toml files
  Reabank.*          REAPER .reabank files
  Library.*          opening any instrument file; finding the instrument a virtual instrument is based on
  Layout.*           pages of knobs and buttons; placing, moving and switching controls; the automatic layout
  Kmt.*              reading and writing .kmt files
  History.*          undo and redo
src/app/             the wxWidgets program
  App.cpp            start-up and command line
  MainFrame.*        the main window, menus and commands
  SlotDialog.*       the Edit control dialog
  LayoutDialogs.*    the MIDI channels, Copy pages for another channel, Keyboard zones, Wheels, touch strip and
                     pedals, and Picture and MIDI output dialogs
  TableView.*        the lists: a Windows list view, or a native table (wxDataViewCtrl) on macOS
  ContextHelp.*      F1 help: shows each control's help in a web view (wxWebView), or a text box without one
  HelpTexts.cpp      the help texts and the keyboard shortcut list
  Announce.h         screen reader helpers: spoken messages and accessible names
  Announce_msw.cpp   Windows: spoken messages (UI Automation notifications)
  Accessibility_msw.cpp   Windows: accessible names (MSAA dynamic annotation)
  Announce_mac.mm    macOS: VoiceOver announcements and accessible names
  Announce_generic.cpp    other platforms: does nothing
tests/               tests (Tests.cpp for the template logic, DialogTests.cpp for the dialogs, accessibility_test.py for
                     the running program) and their instrument files
tools/               record-switches.py, which records the CC values a synth's switches send (Windows, Python 3)
testing.md           the tests a person still has to do, with software and with instruments, and their results
docs/                release notes and drafts of announcements
packaging/           scripts that make the portable versions, make-windows-portable.ps1 and make-mac-portable.sh, and
                     check-mac-app.sh, which checks that the Mac app starts
triplets/            vcpkg settings for the Mac libraries: static, for macOS 11 and later
.github/workflows/   the Windows and Mac builds on GitHub Actions
samples/kmt/         templates made by Komplete Kontrol, which the .kmt format was worked out from
templates/           finished templates made with K-MIDI (see Finished templates)
```

The Korg opsix template is from
[laserbeak/Komplete-Kontrol-MK3-Stuff](https://github.com/laserbeak/Komplete-Kontrol-MK3-Stuff). The UDO Super 6
template was posted in the Native Instruments forum's
[template sharing thread](https://community.native-instruments.com/discussion/34278). It shows program change
buttons that step down and up, and buttons that send one value. It has Unix line endings, as posted. The `.ins`
test files are copied from Asp's tests.

## Tests

`ctest --preset windows-tests` runs two programs. `KMidiDialogTests` (Windows only) makes dialogs without showing them,
and checks that looking through the wheels and pedals changes nothing, that the instrument's note names are shown, and
that every control in a dialog has F1 help.
`KMidiTests` checks:

- reading `.ins` files: lists from other files, `BasedOn`, lists based on each other, bank select methods, and
  built-in patch lists
- reading `.toml` files: ranges, value names and value lists, presets, and virtual instruments found in a library
  folder, including an unknown macro
- which folders are searched for the instrument a virtual instrument is based on
- reading `.reabank` files
- the automatic layout, and moving, switching and placing controls
- undo and redo: restoring the layout and selection, joining typed changes into one, and knowing when the
  template is back to how it was saved
- `.kmt` files: the sample reads correctly and writes back with the same structure and formatting; a new template
  has every key the sample has; empty controls get CCs the instrument doesn't use; a template reads back as it was
  written
- program changes: the UDO Super 6 sample's program change, trigger and other controls read and write back
  unchanged; placing program change buttons and knobs; presets-only instruments
- buttons that step through named values
- note buttons and relative knobs read, written and placed
- the wheels, touch strip and pedals read and set, with only the ones changed rewritten
- named notes and bank select read, offered and placed
- laying out again keeps everything but the controls
- keyboard zones split and joined, and their settings written, read back and kept
- picture sizes read from PNG, JPEG and WebP files, and the picture, hide-name and MIDI output settings set
- channels and keyboard zones: copying pages for another channel, placing and switching controls on other
  channels, splitting the keyboard, and controls K-MIDI can't edit being kept as they were
- the finished templates in `templates/` read and write back byte for byte
- templates other people made: blank and "CC n" controls, page names, short rows, the keyboard's default colour,
  and wheels and pedals on channels of their own are written back as they were

`tests/accessibility_test.py` runs the real program and checks what a screen reader is given (Windows only; it needs
Python and `python -m pip install comtypes`). It checks that every control has a name and is reached with Tab, that F1 help
opens with the focus in it and goes back when closed, what is announced when placing, undoing and redoing, and the question
asked on closing. It uses hidden desktops, so it doesn't disturb the screen, the focus or a screen reader, and takes under a
minute:

```
python tests/accessibility_test.py build\windows-vs2022\Release\K-MIDI.exe templates
```

With `--real-keys` it checks F1 and Escape in the main window and the dialogs instead. That types into windows on the desktop, so it only runs
on a build machine: GitHub Actions does it on every push. Neither can tell how a screen reader reads all this: see
testing.md.

`KMidiTests --templates "C:\path\to\folder"` opens every `.kmt` in a folder and its subfolders, writes each
back, and lists the settings that writing changes: the first five for each file, or all of them with `--all`
after the folder. Use it with templates other people made to find what K-MIDI doesn't keep.

To check a whole folder of instrument files, such as an Asp checkout's instruments:

```
KMidiTests --library "C:\path\to\Asp\data\instruments"
```

This reads every `.ins`, `.toml` and `.reabank` file in the folder and its subfolders, resolves virtual
instruments, makes the automatic layout and writes a template for each instrument, then reports any file that
failed and any unknown macros.
