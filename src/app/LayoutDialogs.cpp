#include "LayoutDialogs.h"

#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/menuitem.h>
#include <wx/msgdlg.h>
#include <wx/sizer.h>
#include <wx/spinctrl.h>
#include <wx/stattext.h>

#include "Announce.h"
#include "ContextHelp.h"

using namespace kmidi;

namespace {

// Adds a label and its control to a two-column grid. The label is created first, so Windows screen readers name the
// control after it; VoiceOver is given the name explicitly.
template <typename Control>
Control* addRow(wxWindow* parent, wxFlexGridSizer* grid, const wxString& text, Control* control,
                wxStaticText** labelOut = nullptr) {
    auto* label = new wxStaticText(parent, wxID_ANY, text);
    if (labelOut) *labelOut = label;
    grid->Add(label, 0, wxALIGN_CENTER_VERTICAL);
    control->MoveAfterInTabOrder(label);
    grid->Add(control, 1, wxEXPAND);
    wxString name = wxStripMenuCodes(text);
    if (name.EndsWith(":")) name.RemoveLast();
    a11y::setName(control, name);
    return control;
}

// "The template's channel (1)", then "1" to "16"
wxChoice* channelChoice(wxWindow* parent, int templateChannel, int channel) {
    auto* choice = new wxChoice(parent, wxID_ANY);
    choice->Append(wxString::Format("The template's channel (%d)", templateChannel + 1));
    for (int c = 1; c <= 16; ++c) choice->Append(wxString::Format("%d", c));
    choice->SetSelection(channel == kTemplateChannel ? 0 : channel + 1);
    return choice;
}

int channelFrom(const wxChoice* choice) {
    int selection = choice->GetSelection();
    return selection <= 0 ? kTemplateChannel : selection - 1;
}

void finish(wxDialog* dialog, wxSizer* top, const char* helpText) {
    top->Add(dialog->CreateStdDialogButtonSizer(wxOK | wxCANCEL), 0, wxEXPAND | wxALL, 10);
    dialog->SetSizerAndFit(top);
    help::set(dialog, dialog->GetTitle(), helpText);
    help::set(dialog->FindWindow(wxID_OK), "OK", help::kSlotOk);
    help::set(dialog->FindWindow(wxID_CANCEL), "Cancel", help::kSlotCancel);
    help::enableF1(dialog);
    dialog->CentreOnParent();
}

}  // namespace

// ---- Copy pages ---------------------------------------------------------------------------------

CopyPagesDialog::CopyPagesDialog(wxWindow* parent, int pageCount, int templateChannel)
    : wxDialog(parent, wxID_ANY, "Copy pages for another channel") {
    auto* top = new wxBoxSizer(wxVERTICAL);
    top->Add(new wxStaticText(this, wxID_ANY,
                              "The copies are added after the last page, with every control sending on the channel "
                              "you choose."),
             0, wxALL, 10);
    auto* grid = new wxFlexGridSizer(2, 6, 10);
    grid->AddGrowableCol(1);
    first_ = addRow(this, grid, "&First page to copy:",
                    new wxSpinCtrl(this, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS,
                                   1, pageCount, 1));
    last_ = addRow(this, grid, "&Last page to copy:",
                   new wxSpinCtrl(this, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 1,
                                  pageCount, pageCount));
    channel_ = addRow(this, grid, "&Channel for the copies:", new wxChoice(this, wxID_ANY));
    for (int c = 1; c <= 16; ++c) channel_->Append(wxString::Format("%d", c));
    channel_->SetSelection((templateChannel + 1) % 16);  // the next channel, as two-part synths often use
    help::set(first_, "First page to copy", help::kCopyFirst);
    help::set(last_, "Last page to copy", help::kCopyLast);
    help::set(channel_, "Channel for the copies", help::kCopyChannel);
    top->Add(grid, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 10);
    finish(this, top, help::kCopyPagesDialog);
    first_->SetFocus();
}

bool CopyPagesDialog::TransferDataFromWindow() {
    if (first_->GetValue() > last_->GetValue()) {
        wxMessageBox("The first page must not be after the last page.", GetTitle(), wxOK | wxICON_WARNING, this);
        first_->SetFocus();
        return false;
    }
    return true;
}

int CopyPagesDialog::firstPage() const { return first_->GetValue() - 1; }
int CopyPagesDialog::lastPage() const { return last_->GetValue() - 1; }
int CopyPagesDialog::channel() const { return channel_->GetSelection(); }

// ---- Keyboard -----------------------------------------------------------------------------------

KeyboardDialog::KeyboardDialog(wxWindow* parent, const kmidi::Layout& layout)
    : wxDialog(parent, wxID_ANY, "Keyboard zones") {
    auto* top = new wxBoxSizer(wxVERTICAL);
    const std::vector<KeyZone>& zones = layout.zones;
    if (zones.size() > 2)
        top->Add(new wxStaticText(this, wxID_ANY,
                                  wxString::Format("This template's keyboard has %zu zones. OK replaces them with "
                                                   "the zones set here.",
                                                   zones.size())),
                 0, wxALL, 10);
    auto* grid = new wxFlexGridSizer(2, 6, 10);
    grid->AddGrowableCol(1);
    wxString modes[] = {"One zone for the whole keyboard", "Split into a lower and an upper zone"};
    mode_ = addRow(this, grid, "&Keyboard:", new wxChoice(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, 2, modes));
    bool split = zones.size() == 2;
    mode_->SetSelection(split ? 1 : 0);

    int templateChannel = layout.midiChannel;
    wholeChannel_ = addRow(this, grid, "Channel for the &whole keyboard:",
                           channelChoice(this, templateChannel, zones.size() == 1 ? zones[0].channel : kTemplateChannel));

    splitKey_ = addRow(this, grid, "Lowest key of the &upper zone:", new wxChoice(this, wxID_ANY));
    for (int key = 1; key <= 127; ++key)
        splitKey_->Append(wxString::FromUTF8(noteDescription(key)));
    int lowestUpper = split ? zones[0].highestKey + 1 : 60;
    splitKey_->SetSelection(std::clamp(lowestUpper, 1, 127) - 1);
    // A new split sends the upper keys to a second part on the next channel, as the UDO Super Gemini does
    lowerChannel_ = addRow(this, grid, "Channel for the l&ower zone:",
                           channelChoice(this, templateChannel, split ? zones[0].channel : kTemplateChannel));
    upperChannel_ = addRow(this, grid, "Channel for the u&pper zone:",
                           channelChoice(this, templateChannel, split ? zones[1].channel : (templateChannel + 1) % 16));

    help::set(mode_, "Keyboard", help::kKeyboardMode);
    help::set(wholeChannel_, "Channel for the whole keyboard", help::kKeyboardWholeChannel);
    help::set(splitKey_, "Lowest key of the upper zone", help::kKeyboardSplitKey);
    help::set(lowerChannel_, "Channel for the lower zone", help::kKeyboardLowerChannel);
    help::set(upperChannel_, "Channel for the upper zone", help::kKeyboardUpperChannel);
    mode_->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) { updateEnabled(); });

    top->Add(grid, 1, wxEXPAND | wxALL, 10);
    finish(this, top, help::kKeyboardDialog);
    updateEnabled();
    mode_->SetFocus();
}

void KeyboardDialog::updateEnabled() {
    bool split = mode_->GetSelection() == 1;
    wholeChannel_->Enable(!split);
    splitKey_->Enable(split);
    lowerChannel_->Enable(split);
    upperChannel_->Enable(split);
}

void KeyboardDialog::apply(kmidi::Layout& layout) const {
    if (mode_->GetSelection() == 1)
        layout.splitKeyboard(splitKey_->GetSelection() + 1, channelFrom(lowerChannel_), channelFrom(upperChannel_));
    else
        layout.wholeKeyboard(channelFrom(wholeChannel_));
}

// ---- Wheels, touch strip and pedals --------------------------------------------------------------

namespace {

// In the order of the Controllers struct
const char* const kControllerNames[] = {"Pitch bend wheel", "Modulation wheel",   "Touch strip",       "Sustain pedal",
                                        "Expression pedal", "Assignable pedal 1", "Assignable pedal 2"};
constexpr int kControllerCount = 7;
constexpr int kFirstPedal = 3;

wxSpinCtrl* spin(wxWindow* parent, int maximum) {
    return new wxSpinCtrl(parent, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0,
                          maximum, 0);
}

wxString channelText(int channel, int templateChannel) {
    return channel == kTemplateChannel ? wxString::Format("channel %d (the template's)", templateChannel + 1)
                                       : wxString::Format("channel %d", channel + 1);
}

wxString mappingText(const ControllerMapping& m, int templateChannel) {
    return wxString::Format("%s on %s, %d to %d", m.pitchBend ? wxString("pitch bend") : wxString::Format("CC %d", m.cc),
                            channelText(m.channel, templateChannel), m.minimum, m.maximum);
}

}  // namespace

ControllersDialog::ControllersDialog(wxWindow* parent, const Controllers& controllers, int templateChannel)
    : wxDialog(parent, wxID_ANY, "Wheels, touch strip and pedals"),
      controllers_(controllers),
      templateChannel_(templateChannel) {
    auto* top = new wxBoxSizer(wxVERTICAL);
    auto* grid = new wxFlexGridSizer(2, 6, 10);
    grid->AddGrowableCol(1);
    controller_ = addRow(this, grid, "C&ontroller:", new wxChoice(this, wxID_ANY));
    for (int i = 0; i < kControllerCount; ++i) controller_->Append(itemText(i));
    wxString modes[] = {"Off", "Continuous, such as an expression pedal", "Switch, such as a sustain pedal"};
    pedalMode_ = addRow(this, grid, "&Pedal works as:",
                        new wxChoice(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, 3, modes));
    wxString sends[] = {"A CC", "Pitch bend"};
    sends_ = addRow(this, grid, "&Sends:", new wxChoice(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, 2, sends));
    cc_ = addRow(this, grid, "&CC number:", spin(this, 127), &ccLabel_);
    channel_ = addRow(this, grid, "MIDI c&hannel:", channelChoice(this, templateChannel, kTemplateChannel),
                      &channelLabel_);
    ringCc_ = addRow(this, grid, "&Ring CC number:", spin(this, 127));
    ringChannel_ = addRow(this, grid, "Ring MIDI cha&nnel:", channelChoice(this, templateChannel, kTemplateChannel));
    minimum_ = addRow(this, grid, "&Lowest value:", spin(this, 16383));
    maximum_ = addRow(this, grid, "H&ighest value:", spin(this, 16383));
    grid->AddSpacer(0);
    invert_ = new wxCheckBox(this, wxID_ANY, "Re&verse the pedal");
    grid->Add(invert_);
    grid->AddSpacer(0);
    swap_ = new wxCheckBox(this, wxID_ANY, "S&wap tip and ring");
    grid->Add(swap_);

    help::set(controller_, "Controller", help::kControllersChoice);
    help::set(pedalMode_, "Pedal works as", help::kControllersPedalMode);
    help::set(sends_, "Sends", help::kControllersSends);
    help::set(cc_, "CC number", help::kControllersCc);
    help::set(channel_, "MIDI channel", help::kControllersChannel);
    help::set(ringCc_, "Ring CC number", help::kControllersRing);
    help::set(ringChannel_, "Ring MIDI channel", help::kControllersRing);
    help::set(minimum_, "Lowest value", help::kControllersRange);
    help::set(maximum_, "Highest value", help::kControllersRange);
    help::set(invert_, "Reverse the pedal", help::kControllersInvert);
    help::set(swap_, "Swap tip and ring", help::kControllersSwap);

    controller_->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        save(shown_);
        controller_->SetString(shown_, itemText(shown_));
        shown_ = controller_->GetSelection();
        load(shown_);
    });
    pedalMode_->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        // Show the settings the pedal has, or would have, when working the new way
        const PedalSettings* p = pedalAt(shown_);
        auto mode = static_cast<PedalSettings::Mode>(pedalMode_->GetSelection());
        const ControllerMapping& m = mode == PedalSettings::Mode::Switch ? p->tip : p->continuous;
        cc_->SetValue(m.cc);
        channel_->SetSelection(m.channel == kTemplateChannel ? 0 : m.channel + 1);
        minimum_->SetValue(m.minimum);
        maximum_->SetValue(m.maximum);
        updateEnabled();
    });
    sends_->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        // The whole range of the new kind of message: 0 to 127 for a CC, 0 to 16383 for pitch bend
        updateEnabled();
        minimum_->SetValue(0);
        maximum_->SetValue(sends_->GetSelection() == 1 ? 16383 : 127);
    });

    top->Add(grid, 1, wxEXPAND | wxALL, 10);
    finish(this, top, help::kControllersDialog);
    controller_->SetSelection(0);
    load(0);
    controller_->SetFocus();
}

ControllerMapping* ControllersDialog::mappingAt(int index) {
    ControllerMapping* mappings[] = {&controllers_.pitchWheel, &controllers_.modWheel, &controllers_.touchStrip};
    return index < kFirstPedal ? mappings[index] : nullptr;
}

PedalSettings* ControllersDialog::pedalAt(int index) {
    PedalSettings* pedals[] = {&controllers_.sustain, &controllers_.expression, &controllers_.assign1,
                               &controllers_.assign2};
    return index >= kFirstPedal ? pedals[index - kFirstPedal] : nullptr;
}

wxString ControllersDialog::itemText(int index) const {
    auto* self = const_cast<ControllersDialog*>(this);
    wxString text = wxString(kControllerNames[index]) + ": ";
    if (const ControllerMapping* m = self->mappingAt(index))
        return text + (m->known ? mappingText(*m, templateChannel_) : wxString("kept as in the template"));
    const PedalSettings& p = *self->pedalAt(index);
    if (!p.known) return text + "kept as in the template";
    switch (p.mode) {
        case PedalSettings::Mode::Off: return text + "off";
        case PedalSettings::Mode::Continuous:
            return text + "continuous, " + mappingText(p.continuous, templateChannel_) + (p.invert ? ", reversed" : "");
        case PedalSettings::Mode::Switch:
            return text + wxString::Format("switch, tip CC %d on %s, ring CC %d on %s%s", p.tip.cc,
                                           channelText(p.tip.channel, templateChannel_), p.ring.cc,
                                           channelText(p.ring.channel, templateChannel_), p.invert ? ", reversed" : "");
    }
    return text;
}

void ControllersDialog::load(int index) {
    auto setChannel = [](wxChoice* choice, int channel) {
        choice->SetSelection(channel == kTemplateChannel ? 0 : channel + 1);
    };
    const ControllerMapping* m = mappingAt(index);
    const PedalSettings* p = pedalAt(index);
    // A switch pedal shows its tip in the main fields and its ring below
    const ControllerMapping& main = m ? *m : p->mode == PedalSettings::Mode::Switch ? p->tip : p->continuous;
    pedalMode_->SetSelection(p ? static_cast<int>(p->mode) : 0);
    sends_->SetSelection(main.pitchBend ? 1 : 0);
    cc_->SetValue(main.cc);
    setChannel(channel_, main.channel);
    ringCc_->SetValue(p ? p->ring.cc : 65);
    setChannel(ringChannel_, p ? p->ring.channel : kTemplateChannel);
    minimum_->SetValue(main.minimum);
    maximum_->SetValue(main.maximum);
    invert_->SetValue(p && p->invert);
    swap_->SetValue(p && p->swapTipRing);
    updateEnabled();
}

void ControllersDialog::save(int index) {
    auto fill = [this](ControllerMapping& m, bool pitchBendAllowed) {
        m.pitchBend = pitchBendAllowed && sends_->GetSelection() == 1;
        m.cc = cc_->GetValue();
        m.channel = channelFrom(channel_);
        m.minimum = minimum_->GetValue();
        m.maximum = maximum_->GetValue();
    };
    if (ControllerMapping* m = mappingAt(index)) {
        if (m->known) fill(*m, true);
        return;
    }
    PedalSettings& p = *pedalAt(index);
    if (!p.known) return;
    p.mode = static_cast<PedalSettings::Mode>(pedalMode_->GetSelection());
    if (p.mode == PedalSettings::Mode::Continuous) {
        fill(p.continuous, false);
        p.swapTipRing = swap_->GetValue();
    } else if (p.mode == PedalSettings::Mode::Switch) {
        fill(p.tip, false);
        p.ring.cc = ringCc_->GetValue();
        p.ring.channel = channelFrom(ringChannel_);
        p.ring.minimum = p.tip.minimum;
        p.ring.maximum = p.tip.maximum;
    }
    if (p.mode != PedalSettings::Mode::Off) p.invert = invert_->GetValue();
}

void ControllersDialog::updateEnabled() {
    int index = controller_->GetSelection();
    bool pedal = index >= kFirstPedal;
    bool known = pedal ? pedalAt(index)->known : mappingAt(index)->known;
    auto mode = static_cast<PedalSettings::Mode>(pedalMode_->GetSelection());
    bool on = known && (!pedal || mode != PedalSettings::Mode::Off);
    bool isSwitch = pedal && mode == PedalSettings::Mode::Switch;
    bool pitchBend = !pedal && sends_->GetSelection() == 1;
    pedalMode_->Enable(known && pedal);
    sends_->Enable(known && !pedal);
    cc_->Enable(on && !pitchBend);
    channel_->Enable(on);
    ringCc_->Enable(on && isSwitch);
    ringChannel_->Enable(on && isSwitch);
    minimum_->Enable(on);
    maximum_->Enable(on);
    invert_->Enable(on && pedal);
    swap_->Enable(on && pedal && mode == PedalSettings::Mode::Continuous);
    int top = pitchBend ? 16383 : 127;
    minimum_->SetRange(0, top);
    maximum_->SetRange(0, top);
    // A switch's main fields are its tip's, and its values those sent when released and pressed
    wxString ccText = isSwitch ? "Tip &CC number:" : "&CC number:";
    wxString channelLabelText = isSwitch ? "Tip MIDI c&hannel:" : "MIDI c&hannel:";
    if (ccLabel_->GetLabel() != ccText) {
        ccLabel_->SetLabel(ccText);
        a11y::setName(cc_, isSwitch ? "Tip CC number" : "CC number");
        channelLabel_->SetLabel(channelLabelText);
        a11y::setName(channel_, isSwitch ? "Tip MIDI channel" : "MIDI channel");
    }
}

bool ControllersDialog::TransferDataFromWindow() {
    save(shown_);
    for (int i = 0; i < kControllerCount; ++i) {
        const ControllerMapping* m = mappingAt(i);
        const PedalSettings* p = pedalAt(i);
        const ControllerMapping* check = m ? m
                                         : p->mode == PedalSettings::Mode::Continuous ? &p->continuous
                                         : p->mode == PedalSettings::Mode::Switch     ? &p->tip
                                                                                       : nullptr;
        if (check && check->minimum > check->maximum) {
            controller_->SetSelection(i);
            shown_ = i;
            load(i);
            wxMessageBox(wxString::Format("The %s's lowest value must not be above its highest value.",
                                          wxString(kControllerNames[i]).Lower()),
                         GetTitle(), wxOK | wxICON_WARNING, this);
            minimum_->SetFocus();
            return false;
        }
    }
    return true;
}
