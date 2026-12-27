#include "SlotDialog.h"

#include <algorithm>

#include <wx/menuitem.h>

#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/msgdlg.h>
#include <wx/sizer.h>
#include <wx/spinctrl.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>

#include "Announce.h"
#include "ContextHelp.h"

using namespace kmidi;

SlotDialog::SlotDialog(wxWindow* parent, SlotId id, const Slot& slot, const Parameter* parameter,
                       int templateChannel, const std::map<int, std::string>& noteNames)
    : wxDialog(parent, wxID_ANY, wxString::FromUTF8("Edit " + describe(id))), id_(id), slot_(slot) {
    auto* top = new wxBoxSizer(wxVERTICAL);

    // What the control sends, for reference
    wxString sends;
    if (slot.param) {
        sends = "Sends " + wxString::FromUTF8(sendsText(*slot.param));
        // Program change and note have no parameter name of their own to add
        bool program = slot.param->kind == ParamKind::Program || slot.param->kind == ParamKind::Note;
        if (parameter && !program) sends += wxString::FromUTF8(" (" + parameter->name + ")");
        // A program change's names are the presets, too many to list here
        if (parameter && !program && !parameter->valueNames.empty()) {
            wxString names;
            for (const auto& [value, name] : parameter->valueNames)
                names += wxString::Format("%s%d %s", names.empty() ? "" : ", ", value, wxString::FromUTF8(name));
            sends += ". Values: " + names;
        }
    }
    if (!sends.empty()) top->Add(new wxStaticText(this, wxID_ANY, sends), 0, wxALL, 10);

    auto* grid = new wxFlexGridSizer(2, 6, 10);
    grid->AddGrowableCol(1);
    // Each label is created just before its control, so screen readers name the control after it
    auto addRow = [&](const wxString& text, wxWindow* (*make)(wxWindow*)) {
        grid->Add(new wxStaticText(this, wxID_ANY, text), 0, wxALIGN_CENTER_VERTICAL);
        wxWindow* control = make(this);
        grid->Add(control, 1, wxEXPAND);
        // VoiceOver doesn't take a control's name from the label beside it, so it is set explicitly
        wxString name = wxStripMenuCodes(text);
        if (name.EndsWith(":")) name.RemoveLast();
        a11y::setName(control, name);
        return control;
    };

    label_ = static_cast<wxTextCtrl*>(addRow("&Label:", [](wxWindow* p) -> wxWindow* { return new wxTextCtrl(p, wxID_ANY); }));
    label_->SetValue(wxString::FromUTF8(slot.label));
    label_->SetMinSize(wxSize(250, -1));
    help::set(label_, "Label", help::kSlotLabel);

    channel_ = static_cast<wxChoice*>(addRow("MIDI c&hannel:", [](wxWindow* p) -> wxWindow* {
        return new wxChoice(p, wxID_ANY);
    }));
    channel_->Append(wxString::Format("The template's channel (%d)", templateChannel + 1));
    for (int c = 1; c <= 16; ++c) channel_->Append(wxString::Format("%d", c));
    channel_->SetSelection(slot.channel == kTemplateChannel ? 0 : slot.channel + 1);
    help::set(channel_, "MIDI channel", help::kSlotChannel);

    bool knob = id.kind == ControlKind::Knob;
    if (slot.param && slot.param->kind == ParamKind::Note) {
        note_ = static_cast<wxChoice*>(
            addRow("&Note:", [](wxWindow* p) -> wxWindow* { return new wxChoice(p, wxID_ANY); }));
        for (int n = 0; n <= 127; ++n) {
            auto named = noteNames.find(n);
            note_->Append(wxString::FromUTF8(noteDescription(n) + (named == noteNames.end() ? "" : ", " + named->second)));
        }
        note_->SetSelection(std::clamp(slot.pitch, 0, 127));
        help::set(note_, "Note", help::kSlotNote);
        velocity_ = static_cast<wxSpinCtrl*>(addRow("&Velocity:", [](wxWindow* p) -> wxWindow* {
            return new wxSpinCtrl(p, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 1,
                                  127, 100);
        }));
        velocity_->SetValue(std::clamp(slot.velocity, 1, 127));
        help::set(velocity_, "Velocity", help::kSlotVelocity);
    }
    if (knob) {
        knobMode_ = static_cast<wxChoice*>(addRow("&When turned:", [](wxWindow* p) -> wxWindow* {
            // In the order of KnobMode
            wxString choices[] = {"Send values from the lowest to the highest", "Send changes (relative)",
                                  "Send changes (relative offset)"};
            return new wxChoice(p, wxID_ANY, wxDefaultPosition, wxDefaultSize, 3, choices);
        }));
        knobMode_->SetSelection(static_cast<int>(slot.knobMode));
        help::set(knobMode_, "When turned", help::kSlotKnobMode);
    }
    if (!knob) {
        mode_ = static_cast<wxChoice*>(addRow("&When pressed:", [](wxWindow* p) -> wxWindow* {
            // In the order of ButtonMode
            wxString choices[] = {"Toggle between the lowest and highest values", "Step through the values",
                                  "Send one value", "Send the highest value while held, the lowest when released"};
            return new wxChoice(p, wxID_ANY, wxDefaultPosition, wxDefaultSize, 4, choices);
        }));
        mode_->SetSelection(static_cast<int>(slot.mode));
        help::set(mode_, "When pressed", help::kSlotMode);
    }
    auto makeSpin = [](wxWindow* p) -> wxWindow* {
        return new wxSpinCtrl(p, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 127, 0);
    };
    bool trigger = !knob && slot.mode == ButtonMode::Trigger;
    minimum_ = static_cast<wxSpinCtrl*>(addRow(knob ? "L&owest value:" : "L&owest (off) value:", makeSpin));
    minimum_->SetValue(trigger ? 0 : slot.minimum);
    maximum_ = static_cast<wxSpinCtrl*>(addRow(knob ? "&Highest value:" : "&Highest (on) value:", makeSpin));
    maximum_->SetValue(trigger ? 127 : slot.maximum);
    help::set(minimum_, knob ? "Lowest value" : "Lowest (off) value",
              knob ? help::kSlotMinimumKnob : help::kSlotMinimumButton);
    help::set(maximum_, knob ? "Highest value" : "Highest (on) value",
              knob ? help::kSlotMaximumKnob : help::kSlotMaximumButton);
    if (knob) {
        display_ = static_cast<wxChoice*>(
            addRow("&Show value as:", [](wxWindow* p) -> wxWindow* { return new wxChoice(p, wxID_ANY); }));
        for (const KnobDisplayInfo& info : kKnobDisplays) display_->Append(info.label);
        if (!slot.otherDisplay.empty()) {
            display_->Append(wxString::FromUTF8("As in the template (" + slot.otherDisplay + ")"));
            display_->SetSelection(static_cast<int>(kKnobDisplays.size()));
        } else {
            display_->SetSelection(static_cast<int>(slot.display));
        }
        help::set(display_, "Show value as", help::kSlotDisplay);
        step_ = static_cast<wxSpinCtrl*>(addRow("S&tep:", [](wxWindow* p) -> wxWindow* {
            return new wxSpinCtrl(p, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 1,
                                  127, 1);
        }));
        step_->SetValue(std::clamp(slot.step, 1, 127));
        help::set(step_, "Step", help::kSlotKnobStep);
        knobMode_->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) { updateEnabled(); });
    } else {
        value_ = static_cast<wxSpinCtrl*>(addRow("Value s&ent:", makeSpin));
        value_->SetValue(slot.maximum);
        help::set(value_, "Value sent", help::kSlotValue);
        step_ = static_cast<wxSpinCtrl*>(addRow("S&tep:", [](wxWindow* p) -> wxWindow* {
            return new wxSpinCtrl(p, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -127,
                                  127, 1);
        }));
        step_->SetValue(slot.step);
        help::set(step_, "Step", help::kSlotStep);
        grid->AddSpacer(0);
        wrap_ = new wxCheckBox(this, wxID_ANY, "&Go back to the lowest value after the highest");
        wrap_->SetValue(slot.wrap);
        help::set(wrap_, "Go back to the lowest value after the highest", help::kSlotWrap);
        grid->Add(wrap_);
        colourNames_ = colourChoices(slot.colour);
        colour_ = static_cast<wxChoice*>(
            addRow("&Colour:", [](wxWindow* p) -> wxWindow* { return new wxChoice(p, wxID_ANY); }));
        for (const std::string& c : colourNames_) colour_->Append(wxString::FromUTF8(colourLabel(c)));
        colour_->SetSelection(static_cast<int>(
            std::find(colourNames_.begin(), colourNames_.end(), slot.colour) - colourNames_.begin()));
        help::set(colour_, "Colour", help::kSlotColour);
        mode_->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) { updateEnabled(); });
    }

    top->Add(grid, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 10);
    top->Add(CreateStdDialogButtonSizer(wxOK | wxCANCEL), 0, wxEXPAND | wxALL, 10);
    SetSizerAndFit(top);
    help::set(this, GetTitle(), help::kSlotDialog);
    help::set(FindWindow(wxID_OK), "OK", help::kSlotOk);
    help::set(FindWindow(wxID_CANCEL), "Cancel", help::kSlotCancel);
    help::enableF1(this);
    updateEnabled();
    label_->SetFocus();
    label_->SelectAll();
    CentreOnParent();
}

void SlotDialog::updateEnabled() {
    if (knobMode_) {
        bool relative = knobMode_->GetSelection() != static_cast<int>(KnobMode::Absolute);
        step_->Enable(relative);
        minimum_->Enable(!relative);
        maximum_->Enable(!relative);
    }
    if (!mode_) return;
    auto mode = static_cast<ButtonMode>(mode_->GetSelection());
    bool increment = mode == ButtonMode::Increment, trigger = mode == ButtonMode::Trigger;
    step_->Enable(increment);
    wrap_->Enable(increment);
    value_->Enable(trigger);
    minimum_->Enable(!trigger);
    maximum_->Enable(!trigger);
}

bool SlotDialog::TransferDataFromWindow() {
    auto mode = mode_ ? static_cast<ButtonMode>(mode_->GetSelection()) : ButtonMode::Toggle;
    bool trigger = mode_ && mode == ButtonMode::Trigger;
    bool relative = knobMode_ && knobMode_->GetSelection() != static_cast<int>(KnobMode::Absolute);
    if (!trigger && !relative && minimum_->GetValue() > maximum_->GetValue()) {
        wxMessageBox("The lowest value must not be above the highest value.", GetTitle(), wxOK | wxICON_WARNING, this);
        minimum_->SetFocus();
        return false;
    }
    if (mode_ && mode == ButtonMode::Increment && step_->GetValue() == 0) {
        wxMessageBox("The step can't be 0. Use a positive step to go up through the values, or a negative one to go "
                     "down.",
                     GetTitle(), wxOK | wxICON_WARNING, this);
        step_->SetFocus();
        return false;
    }
    wxString label = label_->GetValue();
    if (label.utf8_string() != slot_.label) slot_.customLabel = true;
    slot_.label = label.utf8_string();
    int channel = channel_->GetSelection();
    slot_.channel = channel <= 0 ? kTemplateChannel : channel - 1;
    slot_.minimum = minimum_->GetValue();
    slot_.maximum = maximum_->GetValue();
    if (knobMode_) {
        slot_.knobMode = static_cast<KnobMode>(knobMode_->GetSelection());
        slot_.step = step_->GetValue();
    }
    if (note_) {
        slot_.pitch = note_->GetSelection();
        slot_.velocity = velocity_->GetValue();
    }
    if (display_) {
        int display = display_->GetSelection();
        if (display >= 0 && display < static_cast<int>(kKnobDisplays.size())) {
            slot_.display = kKnobDisplays[display].display;
            slot_.otherDisplay.clear();
        }
    }
    if (mode_) {
        slot_.mode = mode;
        if (trigger) {
            slot_.minimum = 0;
            slot_.maximum = value_->GetValue();
        }
        slot_.step = step_->GetValue();
        slot_.wrap = wrap_->GetValue();
        if (int c = colour_->GetSelection(); c >= 0 && c < static_cast<int>(colourNames_.size()))
            slot_.colour = colourNames_[c];
    }
    return true;
}

Slot SlotDialog::slot() const { return slot_; }
