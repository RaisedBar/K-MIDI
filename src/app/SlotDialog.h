// Edits one knob or button of the template: its label, range, channel, and how it shows or sends its value.
#pragma once

#include <wx/dialog.h>

#include "Instrument.h"
#include "Layout.h"

class wxTextCtrl;
class wxSpinCtrl;
class wxChoice;
class wxCheckBox;
class wxStaticText;

class SlotDialog : public wxDialog {
public:
    // parameter may be null (a template opened without its instrument). templateChannel is 0-15.
    // noteNames are the instrument's names for its notes, if it has any.
    SlotDialog(wxWindow* parent, kmidi::SlotId id, const kmidi::Slot& slot, const kmidi::Parameter* parameter,
               int templateChannel, const std::map<int, std::string>& noteNames);
    kmidi::Slot slot() const;

private:
    void updateEnabled();
    bool TransferDataFromWindow() override;

    kmidi::SlotId id_;
    kmidi::Slot slot_;
    wxTextCtrl* label_ = nullptr;
    wxChoice* channel_ = nullptr;
    wxSpinCtrl* minimum_ = nullptr;
    wxSpinCtrl* maximum_ = nullptr;
    wxChoice* display_ = nullptr;    // knobs
    wxChoice* knobMode_ = nullptr;   // knobs: absolute or relative
    wxChoice* note_ = nullptr;       // note buttons
    wxSpinCtrl* velocity_ = nullptr; // note buttons
    wxChoice* mode_ = nullptr;     // buttons
    wxSpinCtrl* value_ = nullptr;  // the value a trigger button sends
    wxSpinCtrl* step_ = nullptr;     // increment buttons, or relative knobs
    wxCheckBox* wrap_ = nullptr;
    wxChoice* colour_ = nullptr;
    std::vector<std::string> colourNames_;  // the colour each item of colour_ stands for
};
