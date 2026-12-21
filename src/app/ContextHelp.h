// Context-sensitive help (F1), following the 3rd Wave Editor (3wx, src/app/ContextHelp.*).
//
// Windows are given a title and a text, or a function producing the text for help that depends on what is
// selected. F1 shows the help for the focused control, then for the group of controls it belongs to, then for the
// window, as an HTML page in a web view (so screen readers can use browse mode), or in a read-only text box when no
// web view is available. Escape closes it and Shift+F1 lists the keyboard shortcuts.
//
// Help texts are plain text: blank lines separate paragraphs, and lines starting with "- " are list items. Key
// names are written the Windows way (Ctrl, Alt) and shown as Command and Option on a Mac.
#pragma once

#include <wx/window.h>

#include <functional>
#include <vector>

namespace help {

using Provider = std::function<wxString()>;

void set(wxWindow* w, const wxString& title, Provider text);
void set(wxWindow* w, const wxString& title, const wxString& text);
// Describes a group of controls that are laid out together but have no window of their own: F1 on any of them
// shows the group's help after the control's own.
void setGroup(const std::vector<wxWindow*>& members, const wxString& title, const wxString& text);

// The help for 'focus', its group and its window, as plain text ('title' receives the first title).
wxString compose(wxWindow* focus, wxString* title = nullptr);
// Shows the help for 'focus' in a dialog owned by 'parent'.
void show(wxWindow* focus, wxWindow* parent);
// Shows the list of keyboard shortcuts in the same kind of dialog.
void showShortcuts(wxWindow* parent);
// Makes F1 in a dialog show help for its focused control, and Shift+F1 the keyboard shortcuts.
void enableF1(wxWindow* dialog);

// Key names for this platform: "Ctrl+" becomes "Command+" and "Alt+" becomes "Option+" on a Mac.
wxString platformKeys(wxString text);

// ---- K-MIDI's texts (HelpTexts.cpp) ------------------------------------------------------------
extern const char* const kMainWindow;
extern const char* const kTemplateSettings;
extern const char* const kTemplateName;
extern const char* const kMidiChannel;
extern const char* const kColour;
extern const char* const kParameterGroup;
extern const char* const kParameters;
extern const char* const kPlaceKnob;
extern const char* const kPlaceButton;
extern const char* const kControlGroup;
extern const char* const kTemplateControls;
extern const char* const kMoveLeft;
extern const char* const kMoveRight;
extern const char* const kSwitchKind;
extern const char* const kEdit;
extern const char* const kClear;
extern const char* const kSlotDialog;
extern const char* const kSlotLabel;
extern const char* const kSlotMode;
extern const char* const kSlotMinimumKnob;
extern const char* const kSlotMaximumKnob;
extern const char* const kSlotMinimumButton;
extern const char* const kSlotMaximumButton;
extern const char* const kSlotDisplay;
extern const char* const kOptionsDialog;
extern const char* const kOptionsPicture;
extern const char* const kOptionsChoose;
extern const char* const kOptionsRemove;
extern const char* const kOptionsHideName;
extern const char* const kOptionsMidiOutput;
extern const char* const kControllersDialog;
extern const char* const kControllersChoice;
extern const char* const kControllersPedalMode;
extern const char* const kControllersSends;
extern const char* const kControllersCc;
extern const char* const kControllersChannel;
extern const char* const kControllersRing;
extern const char* const kControllersRange;
extern const char* const kControllersInvert;
extern const char* const kControllersSwap;
extern const char* const kSlotKnobMode;
extern const char* const kSlotKnobStep;
extern const char* const kSlotNote;
extern const char* const kSlotVelocity;
extern const char* const kSlotStep;
extern const char* const kSlotWrap;
extern const char* const kSlotColour;
extern const char* const kSlotChannel;
extern const char* const kSlotValue;
extern const char* const kCopyPagesDialog;
extern const char* const kCopyFirst;
extern const char* const kCopyLast;
extern const char* const kCopyChannel;
extern const char* const kChannelsDialog;
extern const char* const kChannelsChoice;
extern const char* const kKeyboardDialog;
extern const char* const kKeyboardZone;
extern const char* const kKeyboardHighestKey;
extern const char* const kKeyboardChannel;
extern const char* const kKeyboardTranspose;
extern const char* const kKeyboardColour;
extern const char* const kKeyboardCurve;
extern const char* const kKeyboardPriority;
extern const char* const kKeyboardOff;
extern const char* const kKeyboardSplit;
extern const char* const kKeyboardJoin;
extern const char* const kSlotOk;
extern const char* const kSlotCancel;
extern const char* const kShortcuts;

}  // namespace help
