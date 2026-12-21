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
    "The MIDI channel, 1 to 16, that every knob and button sends on. The keys, wheels, pedals and touch strip of a "
    "new template are set to it too.\n"
    "Use the Up and Down arrow keys or type a number.";

const char* const kColour =
    "The template's colour in Komplete Kontrol. It is also given to the keys of a new template. Each button has a "
    "colour of its own, set when you edit it.";

// ---- Parameters ---------------------------------------------------------------------------------

const char* const kParameterGroup =
    "The parameters list and its two buttons place the instrument's parameters on the template's controls.\n"
    "Each parameter goes on the first empty control of that kind starting at the control selected in the template "
    "controls list, adding a page if there are none left. A parameter that is already placed moves to its new "
    "control, so each parameter is on one control at most.\n"
    "Only CCs can be placed: Kontrol S MK3 templates can't send RPNs or NRPNs, so those are listed but can't be "
    "placed.";

const char* const kParameters =
    "The instrument's parameters: CCs, then RPNs, then NRPNs, each in number order. The columns are the name, what "
    "it sends (such as CC 74), its range or number of named values, and the control it is placed on.\n"
    "- Enter, Ctrl+P or a double click places the selected parameters on knobs, or on buttons for switches.\n"
    "- Ctrl+K places them on knobs, and Ctrl+Shift+K on buttons.\n"
    "- Shift and Ctrl with the arrow keys or Space select several parameters, which are placed one after another.";

const char* const kPlaceKnob =
    "Places the parameters selected in the parameters list on knobs (Ctrl+K), starting at the control selected in "
    "the template controls list.";

const char* const kPlaceButton =
    "Places the parameters selected in the parameters list on buttons (Ctrl+Shift+K), starting at the control "
    "selected in the template controls list. A button either switches between two values or steps through a range "
    "each time it is pressed.";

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
    "Opens the selected control's settings (Ctrl+E): its label, the values it sends, how a knob shows its value, and "
    "what a button does when pressed.";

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
    "- Step through the values: each press sends the next value, from the lowest to the highest, moving by the "
    "step.";

const char* const kSlotMinimumKnob =
    "The value, 0 to 127, the knob sends when turned all the way down. It can't be above the highest value.";

const char* const kSlotMaximumKnob =
    "The value, 0 to 127, the knob sends when turned all the way up. It can't be below the lowest value.";

const char* const kSlotMinimumButton =
    "For a toggle, the value, 0 to 127, the button sends when switched off. When stepping, the first value. It can't "
    "be above the highest value.";

const char* const kSlotMaximumButton =
    "For a toggle, the value, 0 to 127, the button sends when switched on. When stepping, the last value. It can't "
    "be below the lowest value.";

const char* const kSlotDisplay =
    "How the keyboard shows the knob's value: as a whole number (such as 64), or as a percentage of its range.";

const char* const kSlotStep =
    "How far each press moves through the values, 1 to 127. Only available when the button steps through the "
    "values.";

const char* const kSlotWrap =
    "When stepping, whether a press after the highest value goes back to the lowest. Without it, the button stays at "
    "the highest value. Only available when the button steps through the values.";

const char* const kSlotColour =
    "The button's colour on the keyboard. Violet, Fuchsia, Red and Mint have been checked in Komplete Kontrol; the "
    "others should work but haven't been tried.";

const char* const kSlotOk = "Keeps the changes and closes the dialog. The changes can be undone with Ctrl+Z.";

const char* const kSlotCancel = "Closes the dialog without changing the control. Escape does the same.";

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
    "- Ctrl+L: automatic layout. Ctrl+Shift+N: add a page.";

}  // namespace help
