# Checks for 0.2.0 that need a person

None of these needs a synthesizer. Part 2 may need the keyboard connected.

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
