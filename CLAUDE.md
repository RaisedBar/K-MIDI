# K-MIDI

Notes for carrying on work on this project from any machine. README.md is the full user and developer guide; this
file is the short version plus decisions and what is still to do. Keep it up to date in the same session as any
change.

## What it is

A wxWidgets desktop program (C++, Windows and macOS) that makes MIDI templates (`.kmt` files) for Native
Instruments Kontrol S MK3 keyboards. It reads an instrument definition, places the instrument's controllers (CCs)
on the keyboard's knobs and buttons automatically, and lets the user rearrange and edit them before saving the
template for Komplete Kontrol. It can also open an existing `.kmt` to change it. Controls can send program changes
and have their own MIDI channel, and the keyboard can be split between two channels, for two-part instruments.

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
- Templates posted in the NI forum's template sharing thread (https://community.native-instruments.com/discussion/34278):
  on the main computer, the 67 zips (91 `.kmt` files) are in `C:\Users\tim\Downloads\kmt` (zips in `zips`,
  templates in `extracted`), downloaded on 2026-12-21. They aren't in the repository because they are other
  people's work. `KMidiTests --templates <folder> [--all]` opens each and reports what writing it back changes.
- `templates/`: finished templates made with K-MIDI (UDO Super Gemini, whole keyboard and split). README.md,
  section "Finished templates", describes them. They were generated once by a throwaway program using KMidiCore
  (from the Asp definition `UDO/UDO Super Gemini.toml` in the Asp checkout), so to change them, open them in
  K-MIDI and save. A test checks they read and write back byte for byte, so a change to the writer that changes
  their bytes shows up there.
- `samples/kmt`: templates made by Komplete Kontrol. The `.kmt` format was worked out from them. Korg opsix is
  from laserbeak/Komplete-Kontrol-MK3-Stuff on GitHub. UDO Super 6 is from the NI forum's template sharing thread
  (link under "Still to do") and shows program change buttons (`step` -1 and 1) and `trigger` buttons. It keeps
  its Unix line endings, as posted.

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

- Only CCs and program changes are placed. Kontrol S MK3 templates can't send RPNs or NRPNs, so those are listed
  but not placed. Program change is a pseudo-parameter (ParamKind::Program, number 0) that MainFrame puts first in
  the parameters list; it can be on any number of controls, unlike CCs. Note (ParamKind::Note, number 0, with
  Slot::pitch and Slot::velocity) is second, works the same way, and goes on buttons only.
- Relative knobs: Slot::knobMode (Absolute, Relative, RelativeOffset) with Slot::step. Only relative CCs whose
  behaviour has just a step are read as editable; anything else relative is kept.
- Each control has a channel: kTemplateChannel (-1) follows the template's channel, or 0-15. Placing a parameter
  moves it only from a slot on the template's channel. The wheels, pedals and touch strip always follow the
  template's channel. Reading a `.kmt`, the template's channel is the one most controls use.
- Keyboard zones (Layout::zones) are contiguous, each ending at its upper_key, so a template can split but not
  layer two channels. Any number of zones; KeyboardDialog (LayoutDialogs.*) shows one at a time from a Zone choice,
  with Split this zone (Layout::splitZone, at middle C if inside, the upper part on the next channel) and Join with
  the next zone. KeyZone::followTemplateColour is true for new zones (written as the template's colour) and false
  for zones read from a template. velocityCurve "" is null; priority "" means the template left it out, and it
  stays out.
- Opening a template and saving it must not change it: all 91 posted templates write back unchanged
  (`KMidiTests --templates`, checked 2026-12-21). Run that check after changing the reader or writer.
- Controls K-MIDI can't edit (note_on, relative behaviours, CC 128 or channel 17, anything else unknown) are kept
  as their JSON in Slot::kept and written back unchanged.
- Empty slots read from a template keep their JSON in Slot::blank (`null`, or a "CC n" control with custom_label
  false) and are written back as they were, on the slot's channel. Such a "CC n" control still sends its CC, so
  if a parameter is placed on that CC and channel, the blank gets a spare CC instead, unless it already shared
  the CC when read (Slot::blankShared; Komplete Kontrol's own spare buttons use CCs 112 to 119). Copied pages get
  fresh blanks.
- The wheels, pedals and touch strip follow the template's channel only where they were on it when read
  (Layout::kmtBaseChannel). They are edited through Controllers (Kmt.h: readControllers, setControllers), which
  work on the JSON in Layout::kmtBase (made from the default template for a new layout); setControllers rewrites
  only the controllers that changed, and leaves any it doesn't know (ControllerMapping::known false). All 637 in
  the posted templates are known. The dialog is ControllersDialog in LayoutDialogs.*: one Controller choice whose
  items sum up each controller, with its fields below, rather than tabs. Page names (Page::name) and short rows (Page::knobsRead, buttonsRead) are kept. Knob display modes K-MIDI doesn't know are kept in
  Slot::otherDisplay, and custom_label is kept as read.
- Knob display modes: the six used in posted templates (Layout.cpp, kKnobDisplays, in the order of KnobDisplay),
  with labels from Native Instruments' descriptions (see "Native Instruments' template guide" below).
- A button for a parameter with more than two named values steps through them; the step is the smallest that
  lands in each value's band (Layout.cpp, stepThroughBands).
- The colour names offered (Layout.cpp, kColours) are "" (the keyboard's default), the 17 used in templates
  posted in the NI forum, including LightOrange and WarmYellow, and Black (480 posted buttons use it, seemingly
  unlit). colourLabel gives the names shown: "The keyboard's default", "Light orange".
- Kontrol S MK3 only. The MK2 stores templates in one settings file and isn't supported.
- Templates are written to match Komplete Kontrol's own files byte for byte in structure and formatting. The
  sample `.kmt` keeps Windows line endings (`*.kmt -text` in .gitattributes) because the tests compare against it.
  Shell scripts are kept with Unix line endings.
- Empty controls get CCs the instrument doesn't use.
- The picture, hide-name and MIDI output settings are edited through TemplateOptions (Kmt.h: readOptions,
  setOptions) on Layout::kmtBase, like the controllers; settings a template leaves out stay out until changed.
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

## Native Instruments' template guide

A Native Instruments staff guide to templates is the first post of
https://community.native-instruments.com/discussion/34299 (read 2026-12-21 through the forum's API,
`/api/v2/discussions/34299`, as the page itself loads its text with scripts). The help and README follow it:

- Knob display: integer 0 to 127, percent 0 to 100, bipolar integer -64 to 63, bipolar percent -100 to 100,
  bipolar 50 -50 to 50 percent, General MIDI volume from -inf through -12 dB to 0 dB.
- Relative sends 1 up and 127 down; relative offset 65 up and 63 down; both with a step.
- Note buttons: toggle, gate and trigger as for CCs, with one value, the velocity; the off state is a note off.
- Zones: transposition -127 to 127; velocity Global (null) or Soft 1-3, Linear, Hard 1-3; range C-2 to G8.
- Zone priority (staff post 245406 in https://community.native-instruments.com/discussion/46489, and a
  support article on advanced MIDI routing): only matters in plugin (NKS) mode, not MIDI mode. Keyzone keeps the
  zone's channel there; Plugin lets the instrument take the keys. Komplete Kontrol on its own listens to all
  channels, so a split between hardware and an instrument needs a DAW that filters channels. One user reported
  it seemed to do nothing.
- MIDI output: USB or DIN, with a USB host connection taking priority; dual (both) came later.
- Up to 16 pages. No limit on label length is given; it says the font fades out long names.

## Still to do

- Test the UDO Super Gemini templates on the hardware. The user says the Super Gemini's lower part uses channel 1
  and the upper part channel 2 (the manual says the base channel is the upper layer), and asked for this to be
  tested. Also check that dual mode layers both sounds from notes on channel 1, that CCs on channel 2 edit the
  upper layer, that Perf - and Perf + step through performances, and whether the performance settings respond on
  channel 1.
- Program changes in Komplete Kontrol: the format (`"program_change": {"midi_channel": n}` with the same behaviours
  as a CC) comes from templates posted in the NI forum's template sharing thread
  (https://community.native-instruments.com/discussion/34278); 39 of the 91 downloaded templates use it on buttons and 31 on knobs. No template
  written by K-MIDI has been loaded into Komplete Kontrol yet. The thread
  https://community.native-instruments.com/discussion/37781 has the forum's advice on step-down buttons.
- Bank select isn't sent with program changes (forum posts do it with CC 0 and 32 buttons before a program change).
- The new dialogs (Copy pages for another channel, Keyboard zones, Wheels, touch strip and pedals, Picture and
  MIDI output) and the Edit
  control dialog's new fields haven't been tried with a screen reader yet. In the controllers dialog, check that
  the Tip CC number and Tip MIDI channel names are read after their labels change for a switch pedal.
- Label length isn't limited. kmtHelper (a web tool posted in the forum thread, zip 36 in the downloads) limits
  control labels to 16 characters and the template name to 1-32; not confirmed with Komplete Kontrol.
- Every feature found in the forum survey (2026-12-21, 91 templates) can now be made and edited: knob display modes,
  relative knobs, note buttons, the keyboard's default colour and Black, keyboard zones with their settings, the
  wheels, touch strip and pedals, the picture, hiding the name, and the MIDI output. Still unknown, to check on
  the keyboard: how usb_priority and din_priority behave when both connections are in use. Some Chase Bliss templates use CC 128 on channel 17
  on purpose, apparently for controls that send nothing; K-MIDI keeps them.
- The Mac version builds and passes its tests in GitHub Actions but hasn't been tried on a Mac or with VoiceOver.
  Check that VoiceOver reads list rows, field names and announcements, and that Option+Left and Option+Right move
  a control.
- Code signing: neither the Windows nor the Mac build is signed or notarised yet.
