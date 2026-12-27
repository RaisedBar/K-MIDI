// The texts F1 shows (see ContextHelp.h for how they are written). Keep them in step with README.md.
#include "ContextHelp.h"

namespace help {

// ---- The main window ----------------------------------------------------------------------------

const char* const kMainWindow =
    "K-MIDI makes MIDI templates for Native Instruments Kontrol S MK3 keyboards. A template puts an instrument's "
    "controllers (CCs) on the keyboard's knobs and buttons, so you can play the instrument from the keyboard.\n"
    "To make a template:\n"
    "- Open an instrument definition with File, Open instrument (Ctrl+O): a Cakewalk .ins, Asp .toml or REAPER "
    ".reabank file. Its parameters are placed on the knobs and buttons for you.\n"
    "- Rearrange the controls in the template controls list, and place more parameters from the parameters list.\n"
    "- Set the template's name, MIDI channel and colour at the top of the window.\n"
    "- To move the template's parts to other MIDI channels all at once, use Layout, MIDI channels.\n"
    "- For an instrument with two parts on different channels, use Layout, Copy pages for another channel, and "
    "Layout, Keyboard zones to split the keyboard between them.\n"
    "- Set what the wheels, touch strip and pedals send with Layout, Wheels, touch strip and pedals.\n"
    "- Save the template with File, Save template (Ctrl+S), then copy or import it into Komplete Kontrol.\n"
    "To change a template you made before, open it with File, Open template (Ctrl+Shift+O). Open its instrument "
    "first if you want to place more of its parameters.\n"
    "Every change can be undone with Ctrl+Z and redone with Ctrl+Y. Messages are spoken and also shown in the status "
    "bar at the bottom of the window.";

const char* const kTemplateSettings =
    "The fields at the top of the window apply to the whole template: its name, the MIDI channel it sends on, and "
    "its colour. Changes to them can be undone like any other change.";

const char* const kTemplateName =
    "The name Komplete Kontrol shows for the template. It starts as the instrument's name, and is suggested as the "
    "file name when you first save.\n"
    "Typing a name counts as one change, so one undo (Ctrl+Z) takes back the whole name.";

const char* const kMidiChannel =
    "The MIDI channel, 1 to 16, that the knobs and buttons send on, unless a control is set to a channel of its own "
    "when you edit it. The wheels, pedals and touch strip are set to it too, and so are keyboard zones that use the "
    "template's channel.\n"
    "Use the Up and Down arrow keys or type a number.";

const char* const kColour =
    "The template's colour in Komplete Kontrol. It is also given to the keys of a new template. The keyboard's "
    "default leaves the colour to the keyboard. Each button has a colour of its own, set when you edit it.";

// ---- Parameters ---------------------------------------------------------------------------------

const char* const kParameterGroup =
    "The parameters list and its two buttons place the instrument's parameters on the template's controls.\n"
    "Each parameter goes on the first empty control of that kind starting at the control selected in the template "
    "controls list, adding a page if there are none left. A parameter that is already placed on the template's "
    "channel moves to its new control, so each parameter is on one control at most for each channel. Program change, "
    "bank select and notes can be placed on any number of controls.\n"
    "Only CCs, program changes and notes can be placed: Kontrol S MK3 templates can't send RPNs or NRPNs, so those "
    "are listed but can't be placed.";

const char* const kParameters =
    "The instrument's parameters: program change, note and any bank select first, then CCs, RPNs and NRPNs, each in "
    "number order, then any notes the instrument names, such as a drum machine's sounds. "
    "The columns "
    "are the name, what it sends (such as CC 74), its range or number of named values, and the controls it is "
    "placed on.\n"
    "- Program change: Enter places a pair of buttons that step down and up through the programs, Ctrl+K a knob "
    "that chooses any program, and Ctrl+Shift+K one button that steps up.\n"
    "- Note: Enter, Ctrl+P or Ctrl+Shift+K places a button that plays middle C; edit it to choose the note and "
    "velocity. Only buttons play notes. A note the instrument names has its own row, and its button plays that note "
    "while held.\n"
    "- Bank select: listed when the instrument has numbered banks. Enter places a button that steps through them; the "
    "bank changes at the next program change.\n"
    "- Enter, Ctrl+P or a double click places the selected parameters on knobs, or on buttons for switches.\n"
    "- Ctrl+K places them on knobs, and Ctrl+Shift+K on buttons.\n"
    "- Shift and Ctrl with the arrow keys or Space select several parameters, which are placed one after another.";

const char* const kPlaceKnob =
    "Places the parameters selected in the parameters list on knobs (Ctrl+K), starting at the control selected in "
    "the template controls list.";

const char* const kPlaceButton =
    "Places the parameters selected in the parameters list on buttons (Ctrl+Shift+K), starting at the control "
    "selected in the template controls list. A button switches between two values, steps through a range, sends one "
    "value, or sends a value while it is held. A parameter with more than two named values steps through them, one "
    "press for each.";

// ---- Template controls --------------------------------------------------------------------------

const char* const kControlGroup =
    "The template controls list and the buttons below it arrange the template's knobs and buttons. The buttons act "
    "on the control selected in the list, and so do their shortcuts, wherever the focus is.\n"
    "An empty control can't be moved, switched or edited.";

const char* const kTemplateControls =
    "Every control of every page of the template. Each page lists knobs 1 to 8, then buttons 1 to 8, as they are on "
    "the keyboard. The columns are the control, its label, what it sends, and its settings.\n"
    "- Enter, Ctrl+E or a double click edits the control's label, range and behaviour.\n"
    "- Alt+Left and Alt+Right move the control one place, swapping it with the one it moves over. Knob 8 moves on to "
    "knob 1 of the next page.\n"
    "- Alt+Page Up and Alt+Page Down move it to the same place on the previous or next page.\n"
    "- Ctrl+B switches it between a knob and a button.\n"
    "- Delete or Backspace clears it.\n"
    "- Ctrl+Shift+N adds an empty page at the end.";

const char* const kMoveLeft =
    "Moves the selected control one place left (Alt+Left), swapping it with the control there, which may be empty. "
    "Knob 1 moves to knob 8 of the previous page. Knobs only swap with knobs, and buttons with buttons.";

const char* const kMoveRight =
    "Moves the selected control one place right (Alt+Right), swapping it with the control there, which may be "
    "empty. Knob 8 moves to knob 1 of the next page, and a page is added after the last one if needed.";

const char* const kSwitchKind =
    "Switches the selected control between a knob and a button (Ctrl+B). It goes to the same place in the other row "
    "if that is empty, or else to the next empty control. It keeps its label, but its range and behaviour are reset "
    "for the new kind of control.";

const char* const kEdit =
    "Opens the selected control's settings (Ctrl+E): its label, its MIDI channel, the values it sends, how a knob "
    "shows its value, and what a button does when pressed. Controls kept from an opened template that K-MIDI can't "
    "edit, such as notes, can be moved or cleared but not edited.";

const char* const kClear =
    "Empties the selected control (Delete), so it no longer sends the parameter. You can undo this with Ctrl+Z.";

// ---- Editing a control --------------------------------------------------------------------------

const char* const kSlotDialog =
    "Sets how one knob or button of the template behaves. The text at the top says what it sends, and the names of "
    "the parameter's values if it has any. OK keeps the changes, which can be undone afterwards with Ctrl+Z; Cancel "
    "or Escape discards them.";

const char* const kSlotLabel =
    "The text the keyboard shows for this control. It starts as the parameter's name. The keyboard's displays may "
    "shorten a long label.";

const char* const kSlotMode =
    "What the button does each time it is pressed:\n"
    "- Toggle between the lowest and highest values: each press switches between the off value and the on value.\n"
    "- Step through the values: each press sends the next value, moving by the step: up from the lowest value, or "
    "down from the highest when the step is negative.\n"
    "- Send one value: each press sends the same value, set in Value sent.\n"
    "- Send the highest value while held: the button sends the highest value when pressed and the lowest when "
    "released.";

const char* const kSlotMinimumKnob =
    "The value, 0 to 127, the knob sends when turned all the way down. It can't be above the highest value.";

const char* const kSlotMaximumKnob =
    "The value, 0 to 127, the knob sends when turned all the way up. It can't be below the lowest value.";

const char* const kSlotMinimumButton =
    "For a toggle, the value, 0 to 127, the button sends when switched off, and for a held button when it is "
    "released. When stepping, the lowest value. It can't be above the highest value. For a program change, the "
    "values are program numbers.";

const char* const kSlotMaximumButton =
    "For a toggle, the value, 0 to 127, the button sends when switched on, and for a held button while it is held. "
    "When stepping, the highest value. It can't be below the lowest value.";

const char* const kSlotDisplay =
    "How the keyboard shows the knob's value. Whole number shows the value sent, 0 to 127. Percent shows 0 to 100 "
    "percent. The either-side-of-the-middle choices count from the middle of the range, for settings such as pan "
    "or detune: whole numbers from -64 to 63, percent from -100 to 100, or percent from -50 to 50. Volume in "
    "decibels shows the value as a General MIDI volume, from silent through -12 dB to 0 dB. A knob "
    "from an opened template shown in a way K-MIDI doesn't know also has As in the template, which keeps it.";

const char* const kOptionsDialog =
    "Sets the picture Komplete Kontrol shows on the keyboard's displays for the template, whether the template's "
    "name is hidden over it, and which of the keyboard's MIDI connections the template sends from.";

const char* const kOptionsPicture =
    "Says whether the template has a picture, and if so its format and size in pixels. Komplete Kontrol expects "
    "pictures of 1280 by 212 pixels.";

const char* const kOptionsChoose =
    "Chooses a PNG, JPEG or WebP picture for the template. Komplete Kontrol expects 1280 by 212 pixels; a picture "
    "of another size can be used, after a question, but is stretched to fit. The picture is stored in the template "
    "file.";

const char* const kOptionsRemove = "Removes the template's picture.";

const char* const kOptionsHideName =
    "Hides the template's name on the keyboard's display, for a picture that shows the name itself. It only "
    "matters when the template has a picture.";

const char* const kOptionsMidiOutput =
    "Which of the keyboard's MIDI connections the template sends from: the keyboard's own setting, USB (to a "
    "computer), the MIDI socket (to a hardware instrument), or both. Komplete Kontrol's files call the first two "
    "USB priority and DIN priority; how each behaves when the other connection is in use hasn't been checked.";

const char* const kControllersDialog =
    "Sets what the keyboard's wheels, touch strip and pedals send while the template is in use. Choose a controller "
    "in the Controller list, and its settings are shown below it; each item of the list also sums up that "
    "controller's settings. Changes to each controller are kept as you move between them, and OK saves them all. "
    "A controller the template sets up in a way K-MIDI doesn't know is listed as kept as in the template, and "
    "can't be changed here.";

const char* const kControllersChoice =
    "The controller whose settings are shown: the pitch bend and modulation wheels, the touch strip, the sustain "
    "and expression pedal sockets, and the two assignable pedal sockets. Each item sums up what it sends.";

const char* const kControllersPedalMode =
    "How the pedal plugged into this socket works. Off sends nothing. Continuous is for a pedal that moves through "
    "a range, such as an expression pedal, and sends a CC. Switch is for a pedal that is either pressed or not, "
    "such as a sustain pedal: it sends one CC from the plug's tip and another from its ring, for a double "
    "footswitch.";

const char* const kControllersSends =
    "What a wheel or the touch strip sends: a CC, or pitch bend, which has a range of 0 to 16383 with 8192 in the "
    "middle. Changing it sets the lowest and highest values to the whole range.";

const char* const kControllersCc =
    "The CC the controller sends, 0 to 127. Usually 1 for the modulation wheel, 11 for an expression pedal and 64 "
    "for a sustain pedal. For a switch pedal this is the CC its tip sends.";

const char* const kControllersChannel =
    "The channel the controller sends on. The template's channel follows the MIDI channel field. For a switch pedal "
    "this is the channel its tip sends on.";

const char* const kControllersRing =
    "For a switch pedal: the CC and channel the ring of its plug sends, used by double footswitches. Usually CC 65 "
    "(portamento) on the same channel as the tip.";

const char* const kControllersRange =
    "The values sent at each end of the controller's travel, 0 to 127 for a CC or 0 to 16383 for pitch bend. For a "
    "switch pedal, the values sent when it is released and pressed. The lowest can't be above the highest.";

const char* const kControllersInvert =
    "Reverses the pedal, for pedals that work the opposite way to the one the keyboard expects: a continuous pedal "
    "sends its highest value at the top of its travel, and a switch pedal sends its pressed value when released.";

const char* const kControllersSwap =
    "For a continuous pedal wired the other way round from the one the keyboard expects: swaps the tip and ring of "
    "its plug. Try it if the pedal doesn't respond properly.";

const char* const kSlotKnobMode =
    "What turning the knob sends. Send values from the lowest to the highest is the usual way: the knob's travel "
    "covers the range between the lowest and highest values. The two Send changes choices are for instruments "
    "with endless knobs, which expect each movement as a change up or down rather than a value, so the sound "
    "doesn't jump when you first turn the knob. Relative sends 1 for each step up and 127 for each step down; "
    "relative offset sends 65 up and 63 down. Use them only if the instrument's manual says it understands one of "
    "them. The lowest and highest values aren't used then.";

const char* const kSlotKnobStep =
    "How much each movement of the knob changes the value, 1 to 127, when the knob sends changes. Templates posted "
    "in the Native Instruments forum use 1 for most knobs, and 4 or 32 for coarse ones.";

const char* const kSlotNote =
    "The note the button plays, named as Komplete Kontrol names notes, with middle C (note 60) as C3. Use it for "
    "instruments that do something when a note is played, such as a drum or a key switch.";

const char* const kSlotVelocity =
    "How hard the note is played, 1 to 127. When pressed works as for other buttons: a toggle plays the note on one "
    "press and ends it on the next, a held button plays it while held, and send once only starts it.";

const char* const kSlotStep =
    "How far each press moves through the values: 1 to 127 to go up, or -1 to -127 to go down (a program change "
    "button that steps to the previous program has a step of -1). It can't be 0. Only available when the button "
    "steps through the values.";

const char* const kSlotWrap =
    "When stepping, whether a press after the highest value goes back to the lowest. Without it, the button stays at "
    "the highest value. Only available when the button steps through the values.";

const char* const kSlotColour =
    "The button's colour on the keyboard. Every colour offered is used in templates made with Komplete Kontrol. "
    "The keyboard's default leaves the colour to the keyboard; Black seems to leave the button unlit.";

const char* const kSlotChannel =
    "The MIDI channel the control sends on: the template's channel, set at the top of the main window, or a channel "
    "of its own. Give a control its own channel to reach a second part of an instrument, such as the other layer of "
    "a two-part synth.";

const char* const kSlotValue =
    "The value, 0 to 127, the button sends each time it is pressed, when it is set to send one value. For a program "
    "change, the program number.";

const char* const kSlotOk = "Keeps the changes and closes the dialog. The changes can be undone with Ctrl+Z.";

const char* const kSlotCancel = "Closes the dialog without changing the control. Escape does the same.";

// ---- Layout dialogs -----------------------------------------------------------------------------

const char* const kCopyPagesDialog =
    "Adds copies of some of the template's pages after the last page, with every control set to send on another "
    "MIDI channel. Use it for an instrument with two parts on two channels: lay out the controls for one part, then "
    "copy those pages for the other part's channel. Labels are copied as they are, so you may want to edit them to "
    "say which part each control is for.";

const char* const kCopyFirst = "The first page to copy, counting from 1.";

const char* const kCopyLast = "The last page to copy. It can't be before the first page.";

const char* const kCopyChannel =
    "The MIDI channel, 1 to 16, the copied controls send on. It starts at the channel after the template's.";

const char* const kChannelsDialog =
    "Sets which MIDI channel each part of the template sends on, for when an instrument listens on other channels "
    "than the template's. There is a list for each channel the template uses, saying what sends on it: the "
    "template's own channel, how many controls on which pages, which keys, and the wheels, pedals or touch strip. "
    "Choose the channel to move each one to, and press OK: everything on that channel moves together. For example, "
    "for a two-part synth set to channels 5 and 6, move channel 1 to 5 and channel 2 to 6. Channels can be swapped "
    "in one go. If two channels are moved onto the same one, you are asked first, as their parts would then mix. "
    "Undo takes the change back.";

const char* const kChannelsChoice =
    "The channel, 1 to 16, that everything now on this channel will send on. Its label says what sends on it now.";

const char* const kKeyboardDialog =
    "Sets the keyboard's zones. Each zone is a range of keys next to each other, with its own MIDI channel, "
    "transposition, colour and velocity curve, so a split can send the lower keys to one part of an instrument and "
    "the upper keys to another. Choose a zone in the Zone list, and its settings are shown below it; each item of "
    "the list sums up that zone. Split this zone divides the chosen zone in two, and Join with the next zone joins "
    "it with the one above. Changes are kept as you move between zones, and OK saves them all.\n"
    "A Kontrol S MK3 template can't play two channels from the same key, so to layer two sounds use the "
    "instrument's own layer or dual mode.";

const char* const kKeyboardZone =
    "The zone whose settings are shown, counting up from the lowest keys. Each item says which keys the zone has "
    "and its channel, and whether it is transposed or turned off.";

const char* const kKeyboardHighestKey =
    "The top key of the zone; the next zone starts at the key above it. Notes are named as Komplete Kontrol names "
    "them, with middle C, note 60, as C3. The last zone always ends at the top key, G8, so this isn't available "
    "for it. The next zone must keep at least one key.";

const char* const kKeyboardChannel =
    "The channel the zone's keys play on: the template's channel, which follows the MIDI channel field, or another "
    "one, such as the channel of an instrument's second part.";

const char* const kKeyboardTranspose =
    "How many semitones the zone's notes are moved up (a positive number) or down (a negative one), from -127 to 127. "
    "12 is an octave.";

const char* const kKeyboardColour =
    "The colour of the zone's keys. The template's colour follows the Colour field of the main window, as the keys "
    "of a new template do.";

const char* const kKeyboardCurve =
    "How the zone's notes respond to how hard you play: the keyboard's own setting, or one of Komplete Kontrol's "
    "curves, from Soft 1 to Hard 3.";

const char* const kKeyboardPriority =
    "Matters only when the keyboard is controlling a Komplete Kontrol or Kontakt instrument rather than in MIDI "
    "mode. Plugin, as in a new template, lets the instrument take the zone's keys. Keyzone keeps the zone's own "
    "channel, for example to play a hardware synth from one zone and the instrument from another. Native "
    "Instruments says the instrument must also be set to listen only to its own channel.";

const char* const kKeyboardOff =
    "Stops the zone's keys sending notes, for example to keep part of the keyboard free for something else.";

const char* const kKeyboardSplit =
    "Divides the chosen zone in two, at middle C if that is inside it, or else in the middle. The new upper zone "
    "has the same settings, on the next channel; change its highest key and channel as you need.";

const char* const kKeyboardJoin =
    "Joins the chosen zone with the zone above it, which it takes the keys of. Not available for the last zone.";

// ---- Keyboard shortcuts (Shift+F1) --------------------------------------------------------------

const char* const kShortcuts =
    "Help:\n"
    "- F1: help for the item with the focus.\n"
    "- Shift+F1: this list.\n"
    "Files:\n"
    "- Ctrl+O: open an instrument.\n"
    "- Ctrl+Shift+O: open a template.\n"
    "- Ctrl+S: save the template. Ctrl+Shift+S: save it as a new file.\n"
    "In the parameters list:\n"
    "- Enter or Ctrl+P: place the selected parameters on the next empty knobs (buttons for switches), after the "
    "control selected in the template controls list.\n"
    "- Ctrl+K: place on knobs. Ctrl+Shift+K: place on buttons.\n"
    "In the template controls list (each page lists knobs 1 to 8, then buttons 1 to 8):\n"
    "- Enter or Ctrl+E: edit the control's label and range.\n"
    "- Alt+Left, Alt+Right: move the control left or right, swapping it with the one it moves over. Knob 8 moves on "
    "to knob 1 of the next page.\n"
    "- Alt+Page Up, Alt+Page Down: move it to the previous or next page.\n"
    "- Ctrl+B: switch it between a knob and a button.\n"
    "- Delete: clear it.\n"
    "Anywhere:\n"
    "- Ctrl+Z: undo. Ctrl+Y: redo.\n"
    "- Ctrl+L: automatic layout. Ctrl+Shift+N: add a page.\n"
    "- Ctrl+Shift+H: MIDI channels, to move the template's parts to other channels.";

}  // namespace help
