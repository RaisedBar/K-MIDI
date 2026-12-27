# Testing K-MIDI

The tests for version 0.2.0, with software and with instruments, and their results. Do them in any order. Only part 5
needs an instrument.

Each test has a code, such as WIN-3, and a line starting "Result:". Replace "not tested" with "passed" or "failed", the date,
and what happened. To find what is left, search for "Result: not tested".

What each part needs:

- Part 1, automated tests (AUTO): a computer with the build tools.
- Part 2, Windows and screen reader tests (WIN): a Windows computer with a screen reader.
- Part 3, Mac and VoiceOver tests (MAC): a Mac with macOS 11 or later.
- Part 4, Komplete Kontrol and keyboard tests (KK): Komplete Kontrol and a Kontrol S MK3 keyboard.
- Part 5, instrument tests: the instrument each section names, and the keyboard with its template loaded.

If you can only do a few, start with KK-1, as everything in part 5 depends on it, then WIN-1 to WIN-5, then the JX-03 and
SE-02 switch recordings, JX-1 and SE-1.

## Part 1: Automated tests

Run these again before a release and after any change to the code. Run the commands from the project folder. KMidiTests
is `build\windows-vs2022\Release\KMidiTests.exe`.

- AUTO-1. Build Debug, then run the tests: `cmake --build --preset windows-debug`, then `ctest --preset windows-tests`.
  Expect 2 of 2 to pass.

  Result: passed on 2026-12-27.

- AUTO-2. Make the portable zip, which also runs the Release tests: `.\packaging\make-windows-portable.ps1` in
  PowerShell. Expect `build/windows-vs2022/portable/K-MIDI-0.2.0-portable.zip`.

  Result: passed on 2026-12-27.

- AUTO-3. Read and write back the 91 templates from the forum:
  `KMidiTests --templates "C:\Users\tim\Downloads\kmt\extracted"`. Expect 0 changed and 0 failed.

  Result: passed on 2026-12-27.

- AUTO-4. Read a whole Asp library: `KMidiTests --library "C:\Users\tim\P\Asp\data\instruments"`. Expect 0 failed.

  Result: passed on 2026-12-27, 559 files.

- AUTO-5. Push the branch and check that the Mac build on GitHub Actions passes and makes K-MIDI-0.2.0-mac.zip.

  Result: passed on 2026-12-27, commit 1b1496c.

- AUTO-6. Check the running program's accessibility:
  `python tests/accessibility_test.py build\windows-vs2022\Release\K-MIDI.exe templates`. Expect 0 failed.

  Result: passed on 2026-12-27, 330 checks. It first found number fields with the wrong names in three dialogs, and a
  Picture box that Tab skipped; both are fixed.

- AUTO-7. Check that the Windows build on GitHub Actions passes and makes K-MIDI-0.2.0-portable.zip.

  Result: passed on 2026-12-27, commit e38a051. Earlier runs failed because help pages don't load on the hidden desktop of
  GitHub's computers. The help check now runs there with real keys instead (AUTO-8).

- AUTO-8. Check F1 on every control of the main window and every dialog, and Escape, with a real keyboard's keys. The Windows build does this
  in its step "Check accessibility".

  Result: passed on 2026-12-27, commit e38a051: 235 checks, in the main window and every dialog.

- AUTO-9. Check that the Mac app starts and shows a window, on Apple Silicon and Intel. The Mac build does this in its step
  "Check that the app starts".

  Result: passed on 2026-12-27, commit 1b1496c, on both.

## Part 2: Windows and screen reader tests

Note which screen reader and version you used.

AUTO-6 has already checked names, tab order, focus and messages. These tests are for what your screen reader says.

### Starting

- WIN-1. Unzip K-MIDI-0.2.0-portable.zip into a new folder and run K-MIDI.exe from it. It should start, and Help > About
  should say version 0.2.0.

  Result: not tested.

- WIN-2. Do the same on another computer that has never had K-MIDI or Visual Studio, if you have one. It should start, and
  F1 help should work.

  Result: not tested.

### Help

- WIN-3. Press F1 in the parameters list. The help should be read, and the arrow keys should move through it in browse
  mode. Escape should return to the list. This was a fault with JAWS, so check it with JAWS.

  Result: not tested.

- WIN-4. Press F1 on other fields and in the Edit control dialog. Each should describe the control you were on.

  Result: not tested.

- WIN-5. Press Shift+F1. The list of keyboard shortcuts should be read, and Escape should close it.

  Result: not tested.

### Main window

- WIN-6. Open an instrument with Ctrl+O, such as Asp's Boss DR880. You should hear how many named notes it has.

  Result: not tested.

- WIN-7. Press End in the parameters list. The last row should be a named note. Press Enter: you should hear where it
  went.

  Result: not tested.

- WIN-8. Find Bank select near the top of the list, in an instrument whose file has numbered banks such as
  `templates/Roland SE-02.toml`, and press Enter. You should hear that the bank changes at the next program change.

  Result: not tested.

- WIN-9. On Program change, press Enter. You should hear that a pair of buttons, Program - and Program +, was placed.

  Result: not tested.

- WIN-10. In the template controls list, move a control with Alt+Left, Alt+Right, Alt+Page Up and Alt+Page Down. You
  should hear where it went each time, and the focus should stay on it.

  Result: not tested.

- WIN-11. Press Ctrl+Z and Ctrl+Y. You should hear what was undone and redone.

  Result: not tested.

- WIN-12. Change something and close the window. You should be asked "Save changes to this template?", with only Yes and
  No. Yes, then cancelling the save, should keep the program open. No should close it without saving.

  Result: not tested.

### Edit control dialog

- WIN-13. Press Enter on a note button. Each field should be read with its name, and the Note field should include the
  drum's or pad's name if the instrument names its notes.

  Result: not tested.

- WIN-14. Press Enter on a knob and choose Send changes (relative). The Step field should become available, and the
  lowest and highest values unavailable. Every item of Show value as should be read.

  Result: not tested.

- WIN-15. Press Enter on a button and go through the choices of When pressed. The fields that apply should become
  available, and the others not.

  Result: not tested.

### Layout menu dialogs

In each, every field should be read with its name and value, F1 should describe it, OK should save the changes, and Ctrl+Z should undo them.

- WIN-16. MIDI channels (Ctrl+Shift+H). Each list's label should say what sends on that channel. Moving two channels
  onto one should ask first.

  Result: not tested.

- WIN-17. Copy pages for another channel. You should hear what was added.

  Result: not tested.

- WIN-18. Keyboard zones. Press Split this zone: you should hear the two new zones. Join with the next zone should put
  them back.

  Result: not tested.

- WIN-19. Wheels, touch strip and pedals. Choose the sustain pedal, which is a switch: the fields should now be called
  Tip CC number and Tip MIDI channel. Choose the modulation wheel: they should be CC number and MIDI channel again.

  Result: not tested.

- WIN-20. Wheels, touch strip and pedals. Move through every controller without changing anything and press OK. The
  pitch wheel's range should still be 0 to 16383.

  Result: not tested.

- WIN-21. Picture and MIDI output. Choose a picture: its type and size should be read. Remove it, and try each choice of
  Send MIDI from.

  Result: not tested.

## Part 3: Mac and VoiceOver tests

Use the zip from the Mac build (AUTO-5). Turn on keyboard navigation in System Settings > Keyboard first.

- MAC-1. Open K-MIDI.app for the first time, using Open Anyway in System Settings > Privacy & Security. It should start.
  Note whether the Mac is Apple Silicon or Intel.

  Result: not tested.

- MAC-2. Move through both lists. VoiceOver should read whole rows, with their columns.

  Result: not tested.

- MAC-3. Tab through the main window and the Edit control dialog. Every field should be read with its name, including
  both parts of number fields.

  Result: not tested.

- MAC-4. Place a parameter with Enter, then undo it. You should hear announcements for both.

  Result: not tested.

- MAC-5. In the template controls list, move a control with Option+Left, Option+Right, Option+Page Up and Option+Page
  Down. In the template name field, Option+Left and Option+Right should move by word instead.

  Result: not tested.

- MAC-6. In the template controls list, Enter should edit a control and Delete should clear it.

  Result: not tested.

- MAC-7. Press F1 and Shift+F1, with the Fn key if needed. VoiceOver should read the help, and Escape should close it.

  Result: not tested.

- MAC-8. Open each dialog from the Layout menu. Every field should be read with its name and value.

  Result: not tested.

- MAC-9. Save a template, then close with unsaved changes. The Save changes question should appear with Yes and No.

  Result: not tested.

## Part 4: Komplete Kontrol and keyboard tests

No template written by K-MIDI has been loaded into Komplete Kontrol yet. KK-4 onwards don't need a synthesizer: a program that shows the MIDI received is enough.

- KK-1. Import `templates/Boss DR-880.kmt`. It has program changes, notes and a split, so it tests the most. If it is
  refused, write down the exact message, then try `templates/Moog Voyager.kmt`, then a template with only CCs, to find
  what it objects to.

  Result: not tested.

- KK-2. Check that its pages, names, colours and split are as README.md describes.

  Result: not tested.

- KK-3. Export or save it from Komplete Kontrol and keep the file. Comparing it with the original shows what Komplete
  Kontrol changes.

  Result: not tested.

- KK-4. Program changes: a Patch or Program knob, and the - and + buttons, should send program changes, stepping down
  and up by one and going round at the ends.

  Result: not tested.

- KK-5. Note buttons: a note button should send its note while held. Edit one to toggle: one press should start the note
  and the next end it. Edit one to send one value, and note what it does.

  Result: not tested.

- KK-6. Buttons with several values, such as the octave buttons in `templates/Moog Voyager.kmt`: each press should send
  the next setting.

  Result: not tested.

- KK-7. Relative knobs: make one of each kind. Relative should send 1 for up and 127 for down, and relative offset 65
  and 63.

  Result: not tested.

- KK-8. Knob displays: make a knob with each choice of Show value as, and check what the keyboard shows.

  Result: not tested.

- KK-9. Zones: in a split template, each half should send on its own channel, with its transposition and key colours.
  Try a velocity curve, and a zone that is turned off.

  Result: not tested.

- KK-10. Wheels, touch strip and pedals: change one of each in K-MIDI and check what it sends.

  Result: not tested.

- KK-11. Bank select: the Bank button in `templates/Roland SE-02.kmt` should send CC 0 with values 0 to 4 in turn.

  Result: not tested.

- KK-12. Colours: check a button set to Black, which seems to leave it unlit, and one set to the keyboard's default.

  Result: not tested.

- KK-13. Label length: find how many characters of a control's label and of a template's name the keyboard shows.
  Another tool limits labels to 16 characters and template names to 32.

  Result: not tested.

- KK-14. Picture: add a picture of 1280 by 212 pixels, with and without hiding the template name.

  Result: not tested.

- KK-15. MIDI output: try each choice of Send MIDI from, with both USB and the MIDI socket connected, and note where
  MIDI comes out.

  Result: not tested.

- KK-16. Zone priority: only matters when the keyboard controls a plugin. Compare Plugin and Keyzone, and note any
  difference.

  Result: not tested.

## Part 5: Instrument tests

Before each section, connect the keyboard to the instrument and load the template. Unless a section says otherwise, the instrument should be on MIDI channel 1. README.md, "Finished templates", describes every page.

For every template, first move each control on each page and check that the right setting changes over its whole range. That is what "every control" means below.

### Roland JX-03

You have this one. It needs firmware 1.10 or later. Do JX-1 first: its results let the switches become buttons.

- JX-1. Record the switches.
  - Hold CHORUS and press PATCH 9, then choose 2, so the JX-03 sends control changes over USB.
  - Close any program using its MIDI input. In a command prompt in the project folder, run
    `python tools/record-switches.py`, and type the number of the JX-03's input.
  - Type a switch's name. For each position, move the switch to it, type the position's name and press Enter. For the
    first position, move the switch away and back first, as a synth only sends when something moves.
  - Press Enter without a name when the switch is done, then name the next one. Press Enter without a name again to
    finish.
  - Everything is saved, after each position, in a file whose name starts with "switches". Keep it in the project
    folder.
  - Switches to record: LFO Wave; DCO-1 Range, Wave, LFO and Env; DCO-2 Range, Wave, Cross Mod, LFO and Env; DCO
    envelope polarity; filter envelope polarity; VCA mode; Chorus; and the assign mode (poly, unison, solo).

  Result: not tested.

- JX-2. Every control in `templates/Roland JX-03.kmt`. For switches on knobs, note where on the knob each setting is.

  Result: not tested.

- JX-3. Settings that may use a small range rather than 0 to 127: delay level, delay time, delay feedback, bend range
  and pitch follow. Note the highest value that changes anything.

  Result: not tested.

- JX-4. DCO-2 tune and fine tune: 0 on the display should be the centre.

  Result: not tested.

- JX-5. Portamento button: on and off (127 and 0).

  Result: not tested.

- JX-6. Patch - and Patch +, and the Patch knob: they should reach all 48 patches, A-1 to C-16.

  Result: not tested.

### Roland SE-02

You have this one. Bank D and the pulse width LFO controls need firmware 1.10 or later. Do SE-1 first.

- SE-1. Record the switches, as in JX-1, but set the SE-02 up like this: hold EXIT while turning it on, press 5, turn
  VALUE to USB, and press VALUE to save.
  - Switches to record: the Range and Waveform of each oscillator; XMOD to mod wheel (A, B, C); Glide type; filter
    Normal or Invert; Release; Gate or LFO; LFO Wave, Mode and Sync; and the two LFO mod wheel switches.

  Result: not tested.

- SE-2. Every control in `templates/Roland SE-02.kmt`. For switches on knobs, note where on the knob each setting is.

  Result: not tested.

- SE-3. The buttons Osc Sync, Osc3 Keyboard, Key Trk 1/3, Key Trk 2/3, Multi Trig and Transpose: on and off (127 and 0).

  Result: not tested.

- SE-4. CC 27 and 28 should tune oscillators 2 and 3, with 0 on the display as the centre. Roland's chart calls them OSC
  FINE 1 and 2.

  Result: not tested.

- SE-5. PWM Rate and PWM Depth (CC 116 and 117), which Roland's chart leaves out.

  Result: not tested.

- SE-6. Octave, Transpose and Bend Range: note which values give which settings.

  Result: not tested.

- SE-7. Bank, then Patch +: the bank should change with the patch button. Check all five: A, B, C, User, D.

  Result: not tested.

### Roland JP-08

It needs firmware 1.10 or later.

- JP-1. Every control in `templates/Roland JP-08.kmt`, above all that each switch button reaches every setting in the
  right order. Its values are small numbers (0, 1, 2), from a list in a user's guide.

  Result: not tested.

- JP-2. Chorus: off and three settings. Roland doesn't document it.

  Result: not tested.

- JP-3. Dual: on and off. The panel also sends CC 81 when dual is turned off, and the template doesn't, so check that
  turning it off works fully.

  Result: not tested.

- JP-4. In Dual mode, whether the Lower part receives on the next channel up.

  Result: not tested.

- JP-5. Bend Range (0 to 24, meaning 0 to 12 semitones) and the delay knobs (0 to 15).

  Result: not tested.

- JP-6. Patch - and Patch +: all 64 patches.

  Result: not tested.

### Eventide Blackhole

Don't use the preset buttons while the pedal is in save mode: a program change then saves over that preset.

- BH-1. Every control in `templates/Eventide Blackhole.kmt`.

  Result: not tested.

- BH-2. Tap Tempo: tapping the button in time should set the tempo. The guide gives no value, so the template sends 127.

  Result: not tested.

- BH-3. Active and Freeze: whether they follow the button, 127 on and 0 off, or change on every press.

  Result: not tested.

- BH-4. Lo, Hi and Out Level: 0 on the display should be neutral.

  Result: not tested.

- BH-5. Preset - and Preset +: presets 1 to 127.

  Result: not tested.

### UDO Super Gemini

The layers' channels matter most: an owner says the lower layer uses channel 1 and the upper channel 2, but the manual says the base channel is the upper layer.

- UDO-1. In `templates/UDO Super Gemini.kmt`, whether controls labelled U (channel 2) edit the upper layer and those
  labelled L (channel 1) the lower.

  Result: not tested.

- UDO-2. Dual mode: notes on channel 1 should play both layers.

  Result: not tested.

- UDO-3. `templates/UDO Super Gemini Split.kmt`: keys up to B2 should play the lower part, and from C3 the upper.

  Result: not tested.

- UDO-4. Perf - and Perf + should step through the performances of group A, and the Perf knob should choose any of them.
  It has been reported that group B doesn't respond.

  Result: not tested.

- UDO-5. Whether the performance settings on pages 1 and 2 respond on channel 1.

  Result: not tested.

- UDO-6. Every other control on both layers.

  Result: not tested.

### Moog Voyager

- VOY-1. Every knob in `templates/Moog Voyager.kmt`. They send only the first of the Voyager's two controllers, so check
  that they move the settings over the whole range in 128 steps.

  Result: not tested.

- VOY-2. Oscillator 3's frequency range button (CC 80): which value is Lo. The template assumes 0.

  Result: not tested.

- VOY-3. The pedal bus destinations. The manual's chart looks misprinted, so note what each press chooses.

  Result: not tested.

- VOY-4. The other switch buttons: each press should choose the next setting.

  Result: not tested.

- VOY-5. Preset - and Preset +, and the Preset knob, within the current bank.

  Result: not tested.

### Moog Taurus 3

- TAU-1. Every knob in `templates/Moog Taurus 3.kmt`, which send only the first of each pair of controllers.

  Result: not tested.

- TAU-2. Buttons with several settings (octave, LFO wave and sync, arpeggiator order, pattern and range): each press
  should choose the next setting. They send the lowest value of each band.

  Result: not tested.

- TAU-3. Glide, decay, octave and arpeggiator on, off and latch.

  Result: not tested.

- TAU-4. Preset - and Preset +: presets A1 to M4.

  Result: not tested.

### Groove Synthesis 3rd Wave

Set "MIDI param receive" to CC, or CC and NRPN. The CCs are the 24-voice keyboard's.

- WAVE-1. Every control in `templates/Groove Synthesis 3rd Wave.kmt`.

  Result: not tested.

- WAVE-2. Whether the Part 1 to 4, LFO 1 to 4, Env 3 and Env 4 buttons select as the panel's do. They send 127 while
  held and 0 when let go.

  Result: not tested.

- WAVE-3. Whether Unison, Hold, the effects and the other on and off buttons follow the value, 127 on and 0 off, or
  change on every press.

  Result: not tested.

- WAVE-4. `templates/Groove Synthesis 3rd Wave Multitimbral.kmt`, with "MIDI multitimbral mode" on and "MIDI
  multitimbral ch part 1" set to 4: each part's controls should edit only that part.

  Result: not tested.

- WAVE-5. In the same template, keys below middle C should play part 1, and the rest part 2.

  Result: not tested.

### ASM Hydrasynth Deluxe

Set "Param TX/RX" (MIDI, page 7) to CC.

- HYD-1. Every control in `templates/ASM Hydrasynth Deluxe.kmt`.

  Result: not tested.

- HYD-2. `templates/ASM Hydrasynth Deluxe Multi.kmt`, in Multi mode with "MIDITxRx" set to Separate, Lower on channel 2
  and Upper on 3: controls labelled L should edit the Lower part and those labelled U the Upper.

  Result: not tested.

- HYD-3. In the same template, keys below middle C should play the Lower part, and the rest the Upper.

  Result: not tested.

- HYD-4. Patch - and Patch + within the current bank.

  Result: not tested.

### DSI Prophet '08

Set the Global "MIDI Parameter Receive" to All or CC.

- PRO-1. Every control in `templates/DSI Prophet 08.kmt`. They edit layer A only.

  Result: not tested.

- PRO-2. Whether the fine tunings and the envelope amounts are centred when the display shows 0, which sends 64.

  Result: not tested.

- PRO-3. `templates/DSI Prophet 08 Multi.kmt`, with MultiMode on: controls labelled P2 (channel 2) should reach voices 5
  to 8, and those labelled P1 voices 1 to 4.

  Result: not tested.

- PRO-4. In the same template, keys below middle C should play part 1, and the rest part 2.

  Result: not tested.

- PRO-5. Program - and Program + for each part.

  Result: not tested.

### Boss DR-880

Set it to its factory channels, drums on 10 and bass on 2, and turn on "Rx MIDI Vol".

- DR-1. All 60 pad buttons in `templates/Boss DR-880.kmt`: each should play the pad it is labelled with, whichever pad
  bank is selected.

  Result: not tested.

- DR-2. Keys below middle C should play the bass, and keys from middle C the drums.

  Result: not tested.

- DR-3. Drum Volume and Bass Volume.

  Result: not tested.

- DR-4. Kit -, Kit + and the Kit knob: kits 1 to 100. After User Kits, the next kit change should choose a user kit.

  Result: not tested.
