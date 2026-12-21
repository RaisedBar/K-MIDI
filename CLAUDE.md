# K-MIDI

Notes for carrying on work on this project from any machine. README.md is the full user and developer guide; this
file is the short version plus decisions and what is still to do. Keep it up to date in the same session as any
change.

## What it is

A wxWidgets desktop program (C++, Windows and macOS) that makes MIDI templates (`.kmt` files) for Native
Instruments Kontrol S MK3 keyboards. It reads an instrument definition, places the instrument's controllers (CCs)
on the keyboard's knobs and buttons automatically, and lets the user rearrange and edit them before saving the
template for Komplete Kontrol. It can also open an existing `.kmt` to change it.

Input formats: Cakewalk `.ins`, Asp `.toml` (including virtual instruments, resolved from a library folder), REAPER
`.reabank` (bank and preset names only), and `.kmt`.

Accessibility is a core requirement: the user uses a screen reader. Standard controls only, everything works from
the keyboard, and status changes are spoken.

## Where things are

- Repository: https://github.com/RaisedBar/K-MIDI (private, RaisedBar organisation).
- Releases: https://github.com/RaisedBar/K-MIDI/releases
- Mac builds: GitHub Actions, `.github/workflows/mac.yml`, runs on every push to any branch. The zip is under
  Artifacts on the run's page, or `gh run download --name K-MIDI-mac`.
- Code layout: `src/core` holds the template logic with no user interface (loaders, Layout, Kmt reading and writing,
  History for undo and redo). `src/app` holds the wxWidgets program (MainFrame, SlotDialog, TableView, and the
  Announce and Accessibility files for screen readers per platform). README.md, section "Source code", describes
  each file.
- Tests: `tests/Tests.cpp`, with data in `tests/data`.
- `samples/kmt`: a template made by Komplete Kontrol (Korg opsix, from laserbeak/Komplete-Kontrol-MK3-Stuff on
  GitHub). The `.kmt` format was worked out from it.

## Building and testing

Windows needs Visual Studio 2022 with the C++ desktop workload, and vcpkg with the `VCPKG_ROOT` environment
variable set. vcpkg installs wxWidgets, nlohmann-json and toml++ from `vcpkg.json` on first configure.

    cmake --preset windows-vs2022
    cmake --build --preset windows-release
    ctest --preset windows-tests

The program is `build/windows-vs2022/Release/K-MIDI.exe`. Use `windows-debug` for a debug build. The test preset
runs the Debug configuration, so build Debug before running tests.

To check a whole folder of instrument files (for example an Asp checkout):
`KMidiTests --library "C:\path\to\Asp\data\instruments"`.

macOS uses the `macos-xcode` presets the same way (`macos-release`, `macos-tests`).

Windows installer and portable zip: install Inno Setup 6, then run `.\installer\make-installer.ps1` in PowerShell.
Output goes to `build/windows-vs2022/installer`.

Mac universal app: `installer/make-mac-portable.sh` on a Mac, or let GitHub Actions run it.

The version number is in `project(... VERSION ...)` in CMakeLists.txt and in vcpkg.json; change both before a
release. Version 0.1.0 was released on 2026-11-17 (tag v0.1.0). README.md, section "Publishing a release", gives the steps.

If the project folder is moved or renamed, delete the preset's folder under `build/` and configure again: CMake
records the old path.

## Decisions

- Only CCs are placed. Kontrol S MK3 templates can't send RPN or NRPN, so those are listed but not placed.
- Kontrol S MK3 only. The MK2 stores templates in one settings file and isn't supported.
- Templates are written to match Komplete Kontrol's own files byte for byte in structure and formatting. The
  sample `.kmt` keeps Windows line endings (`*.kmt -text` in .gitattributes) because the tests compare against it.
  Shell scripts are kept with Unix line endings.
- Empty controls get CCs the instrument doesn't use.
- Lists: a Windows list view on Windows. On macOS, wxDataViewCtrl, because wxWidgets draws its own list view there
  and VoiceOver can't read it. The CMake option `KMIDI_TABLE_USE_DATAVIEW=ON` tries the Mac list code on Windows.
- F1 help follows 3wx (src/app/ContextHelp.*): each control is registered with help::set, groups of controls
  laid out by a sizer with help::setGroup, and the texts are in HelpTexts.cpp (keep them in step with README.md).
  The web view is Edge WebView2 on Windows (WebView2Loader.dll is copied next to the program and installed with
  it) and WebKit on macOS. Without WebView2 the help is shown in a read-only text box.
- Spoken messages use UI Automation notifications on Windows and VoiceOver announcements on macOS.
- The program keeps no settings and writes nothing to the registry, so the portable zip is fully portable.
- Mac libraries are linked statically through the vcpkg triplets in `triplets/`, for macOS 11 and later.
- The installer adds K-MIDI to "Open with" for its file types but doesn't make it the default program.

## Still to do

- Program changes: presets are read from every format but not written, because no `.kmt` with a program change
  button has been found to show the format. One saved by Komplete Kontrol would unblock this.
- Colours other than Violet, Fuchsia, Red and Mint haven't been tested in Komplete Kontrol.
- New templates have no picture.
- Label length isn't limited; the keyboard's displays may shorten long labels.
- The Mac version builds and passes its tests in GitHub Actions but hasn't been tried on a Mac or with VoiceOver.
  Check that VoiceOver reads list rows, field names and announcements, and that Option+Left and Option+Right move
  a control.
- Code signing: neither the Windows nor the Mac build is signed or notarised yet.
