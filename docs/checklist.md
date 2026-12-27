# Checks for 0.2.0 that need a person

Parts 1 and 2 need no synthesizer. Part 2 may need the keyboard connected. Part 3 needs the JX-03 and SE-02.

## Part 1: with a screen reader

1. Start K-MIDI and press F1 in the parameters list. The help should be read, and the arrow keys should move through it.
   Escape should return to the list.
2. Open an instrument with Ctrl+O, such as Asp's Boss DR880. You should hear how many named notes it has.
3. Press End in the parameters list. The last row should be a named note. Press Enter: you should hear where it went.
4. Find Bank Select near the top of the list and press Enter. You should hear that the bank changes at the next program
   change.
5. In the template controls list, press Enter on the note button. Each field should be read with its name, and the Note
   field should include the pad's name.
6. Open each of these from the Layout menu and tab through it. Every field should be read with its name and value, and F1
   should describe it: MIDI channels; Copy pages for another channel; Keyboard zones; Wheels, touch strip and pedals;
   Picture and MIDI output.
7. In Wheels, touch strip and pedals, choose the sustain pedal, which is a switch. The fields should now be called Tip CC
   number and Tip MIDI channel. Choose the modulation wheel: they should be CC number and MIDI channel again.
8. In Keyboard zones, press Split this zone. You should hear the two new zones.
9. Change something and close the window. You should be asked "Save changes to this template?", with Yes and No.

## Part 2: with Komplete Kontrol

1. Import `templates/Boss DR-880.kmt`. It has program changes, notes and a split, so it tests the most.
2. If it is refused, import `templates/Moog Voyager.kmt`, then a template with only CCs, to find what it objects to. Keep
   the exact message.
3. If it is accepted, check that its pages, names, colours and split are as README.md describes.
4. Export or save it from Komplete Kontrol and keep the file: comparing it with the original shows what Komplete Kontrol
   changes.

## Part 3: the JX-03 and SE-02

This finds the values their switches use, so the switches can become buttons in the templates.

1. Set the synth to send control changes over USB. On the JX-03, hold CHORUS and press PATCH 9, then choose 2. On the SE-02,
   hold EXIT while turning it on, press 5, turn VALUE to USB, and press VALUE to save.
2. Close any program using the synth's MIDI input. In a command prompt in the project folder, run
   `python tools/record-switches.py`, and type the number of the synth's input.
3. Type a switch's name. For each position, move the switch to it, type the position's name and press Enter. For the first
   position, move the switch away and back first, as a synth only sends when something moves.
4. Press Enter without a name when the switch is done, then name the next switch. Press Enter without a name again to
   finish. Everything is saved, after each position, in a text file whose name starts with "switches".

JX-03 switches to record: LFO Wave; DCO-1 Range, Wave, LFO and Env; DCO-2 Range, Wave, Cross Mod, LFO and Env; DCO envelope
polarity; filter envelope polarity; VCA mode; Chorus; and the assign mode (poly, unison, solo).

SE-02 switches to record: the Range and Waveform of each oscillator; XMOD to mod wheel (A, B, C); Glide type; filter Normal
or Invert; Release; Gate or LFO; LFO Wave, Mode and Sync; and the two LFO mod wheel switches.
