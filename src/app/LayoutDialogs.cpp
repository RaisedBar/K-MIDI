#include "LayoutDialogs.h"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>

#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/menuitem.h>
#include <wx/msgdlg.h>
#include <wx/sizer.h>
#include <wx/spinctrl.h>
#include <wx/textctrl.h>
#include <wx/filedlg.h>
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
    // The control already exists, so the label is moved before it. (Moving the control after the label would leave a
    // number field's text field behind, and screen readers would call it by the label before.)
    label->MoveBeforeInTabOrder(control);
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

// ---- MIDI channels ------------------------------------------------------------------------------

ChannelsDialog::ChannelsDialog(wxWindow* parent, const kmidi::Layout& layout)
    : wxDialog(parent, wxID_ANY, "MIDI channels") {
    auto* top = new wxBoxSizer(wxVERTICAL);
    // Long texts are wrapped by Windows itself, in a label sized for the wrapped text: wxStaticText::Wrap would put
    // line breaks into the text, and screen readers would read them in the controls' names
    auto wrapped = [this](const wxString& text, int width) {
        auto* label = new wxStaticText(this, wxID_ANY, text, wxDefaultPosition, wxDefaultSize, wxST_NO_AUTORESIZE);
        label->Wrap(FromDIP(width));
        wxSize size = label->GetBestSize();
        label->SetLabel(text);
        label->SetMinSize(size);
        label->SetSize(size);
        return label;
    };
    top->Add(wrapped("Choose the channel each part of the template sends on. Everything on a channel moves "
                     "together: its controls, its keys, and the wheels, pedals and touch strip.",
                     460),
             0, wxALL, 10);
    auto* grid = new wxFlexGridSizer(2, 6, 10);
    grid->AddGrowableCol(1);
    bool first = true;
    for (const ChannelUse& use : channelUses(layout)) {
        wxString name = wxString::Format("Channel %d, %s, moves to", use.channel + 1,
                                         wxString::FromUTF8(describeChannelUse(use)));
        // The label is made before its list, so Windows screen readers name the list after it
        grid->Add(wrapped((first ? "&" : "") + name + ":", 360), 0, wxALIGN_CENTER_VERTICAL);
        auto* choice = new wxChoice(this, wxID_ANY);
        grid->Add(choice, 1, wxALIGN_CENTER_VERTICAL);
        a11y::setName(choice, name);
        for (int c = 1; c <= 16; ++c) choice->Append(wxString::Format("%d", c));
        choice->SetSelection(use.channel);
        help::set(choice, wxString::Format("Channel %d", use.channel + 1), help::kChannelsChoice);
        from_.push_back(use.channel);
        to_.push_back(choice);
        first = false;
    }
    top->Add(grid, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 10);
    finish(this, top, help::kChannelsDialog);
    if (!to_.empty()) to_.front()->SetFocus();
}

std::map<int, int> ChannelsDialog::changes() const {
    std::map<int, int> out;
    for (size_t i = 0; i < from_.size(); ++i)
        if (to_[i]->GetSelection() != from_[i]) out[from_[i]] = to_[i]->GetSelection();
    return out;
}

bool ChannelsDialog::TransferDataFromWindow() {
    // Two channels moved onto one would mix their parts; check that this is meant
    std::map<int, std::vector<int>> onto;
    for (size_t i = 0; i < from_.size(); ++i) onto[to_[i]->GetSelection()].push_back(from_[i]);
    for (const auto& [target, sources] : onto) {
        if (sources.size() < 2) continue;
        wxString names;
        for (size_t i = 0; i < sources.size(); ++i)
            names += wxString::Format("%s%d", i == 0 ? "" : i + 1 == sources.size() ? " and " : ", ", sources[i] + 1);
        int answer = wxMessageBox(
            wxString::Format("Channels %s would all send on channel %d, so their parts would play and be edited "
                             "together. Do that anyway? Choose No to pick different channels.",
                             names, target + 1),
            GetTitle(), wxYES_NO | wxNO_DEFAULT | wxICON_WARNING, this);
        if (answer != wxYES) {
            to_[std::find(from_.begin(), from_.end(), sources[1]) - from_.begin()]->SetFocus();
            return false;
        }
    }
    return true;
}

// ---- Keyboard -----------------------------------------------------------------------------------

KeyboardDialog::KeyboardDialog(wxWindow* parent, const kmidi::Layout& layout)
    : wxDialog(parent, wxID_ANY, "Keyboard zones"), layout_(layout) {
    if (layout_.zones.empty()) layout_.zones.emplace_back();
    auto* top = new wxBoxSizer(wxVERTICAL);
    auto* grid = new wxFlexGridSizer(2, 6, 10);
    grid->AddGrowableCol(1);
    zone_ = addRow(this, grid, "&Zone:", new wxChoice(this, wxID_ANY));
    highestKey_ = addRow(this, grid, "Highest &key:", new wxChoice(this, wxID_ANY));
    for (int key = 0; key <= 127; ++key) highestKey_->Append(wxString::FromUTF8(noteDescription(key)));
    channel_ = addRow(this, grid, "MIDI c&hannel:", channelChoice(this, layout_.midiChannel, kTemplateChannel));
    transpose_ = addRow(this, grid, "&Transpose (semitones):",
                        new wxSpinCtrl(this, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize,
                                       wxSP_ARROW_KEYS, -127, 127, 0));
    colour_ = addRow(this, grid, "C&olour:", new wxChoice(this, wxID_ANY));
    curve_ = addRow(this, grid, "&Velocity curve:", new wxChoice(this, wxID_ANY));
    priority_ = addRow(this, grid, "&Priority:", new wxChoice(this, wxID_ANY));
    grid->AddSpacer(0);
    off_ = new wxCheckBox(this, wxID_ANY, "Turn this zone o&ff");
    grid->Add(off_);
    auto* buttons = new wxBoxSizer(wxHORIZONTAL);
    split_ = new wxButton(this, wxID_ANY, "&Split this zone");
    join_ = new wxButton(this, wxID_ANY, "&Join with the next zone");
    buttons->Add(split_, 0, wxRIGHT, 10);
    buttons->Add(join_);

    help::set(zone_, "Zone", help::kKeyboardZone);
    help::set(highestKey_, "Highest key", help::kKeyboardHighestKey);
    help::set(channel_, "MIDI channel", help::kKeyboardChannel);
    help::set(transpose_, "Transpose", help::kKeyboardTranspose);
    help::set(colour_, "Colour", help::kKeyboardColour);
    help::set(curve_, "Velocity curve", help::kKeyboardCurve);
    help::set(priority_, "Priority", help::kKeyboardPriority);
    help::set(off_, "Turn this zone off", help::kKeyboardOff);
    help::set(split_, "Split this zone", help::kKeyboardSplit);
    help::set(join_, "Join with the next zone", help::kKeyboardJoin);

    zone_->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        int wanted = zone_->GetSelection();
        if (!save(shown_)) {
            zone_->SetSelection(shown_);
            return;
        }
        zone_->SetString(shown_, itemText(shown_));
        shown_ = wanted;
        load(shown_);
    });
    split_->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { onSplit(); });
    join_->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { onJoin(); });

    top->Add(grid, 1, wxEXPAND | wxALL, 10);
    top->Add(buttons, 0, wxLEFT | wxRIGHT | wxBOTTOM, 10);
    finish(this, top, help::kKeyboardDialog);
    refreshZones(0);
    zone_->SetFocus();
}

wxString KeyboardDialog::itemText(int index) const {
    const KeyZone& z = layout_.zones[index];
    int channel = layout_.channelOf(z.channel) + 1;
    wxString text = wxString::Format("Zone %d: %s to %s, channel %d%s", index + 1,
                                     wxString::FromUTF8(noteName(layout_.zoneLowestKey(index))),
                                     wxString::FromUTF8(noteName(z.highestKey)), channel,
                                     z.channel == kTemplateChannel ? " (the template's)" : "");
    if (z.transpose) text += wxString::Format(", transposed %s %d", z.transpose > 0 ? "up" : "down", std::abs(z.transpose));
    if (z.disabled) text += ", turned off";
    return text;
}

void KeyboardDialog::refreshZones(int select) {
    zone_->Clear();
    for (int i = 0; i < static_cast<int>(layout_.zones.size()); ++i) zone_->Append(itemText(i));
    shown_ = std::clamp(select, 0, static_cast<int>(layout_.zones.size()) - 1);
    zone_->SetSelection(shown_);
    load(shown_);
}

void KeyboardDialog::load(int index) {
    const KeyZone& z = layout_.zones[index];
    bool last = index + 1 == static_cast<int>(layout_.zones.size());
    highestKey_->SetSelection(std::clamp(z.highestKey, 0, 127));
    highestKey_->Enable(!last);  // the last zone always ends at the top key
    channel_->SetSelection(z.channel == kTemplateChannel ? 0 : z.channel + 1);
    transpose_->SetValue(z.transpose);

    colourNames_ = colourChoices(z.followTemplateColour ? std::string("Violet") : z.colour);
    colour_->Clear();
    colour_->Append("The template's colour");
    for (const std::string& c : colourNames_) colour_->Append(wxString::FromUTF8(colourLabel(c)));
    colour_->SetSelection(z.followTemplateColour
                              ? 0
                              : 1 + static_cast<int>(std::find(colourNames_.begin(), colourNames_.end(), z.colour) -
                                                     colourNames_.begin()));

    curveNames_.clear();
    curve_->Clear();
    for (const VelocityCurveInfo& curve : kVelocityCurves) {
        curveNames_.push_back(curve.kmtName);
        curve_->Append(curve.label);
    }
    if (std::find(curveNames_.begin(), curveNames_.end(), z.velocityCurve) == curveNames_.end()) {
        curveNames_.push_back(z.velocityCurve);
        curve_->Append(wxString::FromUTF8("As in the template (" + z.velocityCurve + ")"));
    }
    curve_->SetSelection(static_cast<int>(std::find(curveNames_.begin(), curveNames_.end(), z.velocityCurve) -
                                          curveNames_.begin()));

    priorityNames_ = {"plugin", "keyzone"};
    priority_->Clear();
    priority_->Append("Plugin");
    priority_->Append("Keyzone");
    if (z.priority != "plugin" && z.priority != "keyzone") {
        priorityNames_.push_back(z.priority);
        priority_->Append(z.priority.empty() ? wxString("Not set, as in the template")
                                             : wxString::FromUTF8("As in the template (" + z.priority + ")"));
    }
    priority_->SetSelection(static_cast<int>(std::find(priorityNames_.begin(), priorityNames_.end(), z.priority) -
                                             priorityNames_.begin()));
    off_->SetValue(z.disabled);
    split_->Enable(z.highestKey > layout_.zoneLowestKey(index));
    join_->Enable(!last);
}

bool KeyboardDialog::save(int index) {
    KeyZone& z = layout_.zones[index];
    bool last = index + 1 == static_cast<int>(layout_.zones.size());
    int highest = last ? 127 : highestKey_->GetSelection();
    int lowest = layout_.zoneLowestKey(index);
    int nextHighest = last ? 128 : layout_.zones[index + 1].highestKey;
    if (highest < lowest || highest >= nextHighest) {
        wxMessageBox(wxString::Format("Zone %d's highest key must be from %s, its lowest key, up to %s, so the next "
                                      "zone keeps at least one key. To make a zone bigger than that, join zones.",
                                      index + 1, wxString::FromUTF8(noteName(lowest)),
                                      wxString::FromUTF8(noteName(nextHighest - 1))),
                     GetTitle(), wxOK | wxICON_WARNING, this);
        highestKey_->SetFocus();
        return false;
    }
    z.highestKey = highest;
    z.channel = channelFrom(channel_);
    z.transpose = transpose_->GetValue();
    int colour = colour_->GetSelection();
    if (colour == 0) {
        z.followTemplateColour = true;
    } else if (colour > 0 && colour <= static_cast<int>(colourNames_.size())) {
        bool same = !z.followTemplateColour && z.colour == colourNames_[colour - 1];
        if (!same) {
            z.followTemplateColour = false;
            z.colour = colourNames_[colour - 1];
        }
    }
    if (int c = curve_->GetSelection(); c >= 0 && c < static_cast<int>(curveNames_.size())) z.velocityCurve = curveNames_[c];
    if (int p = priority_->GetSelection(); p >= 0 && p < static_cast<int>(priorityNames_.size()))
        z.priority = priorityNames_[p];
    z.disabled = off_->GetValue();
    return true;
}

void KeyboardDialog::onSplit() {
    if (!save(shown_)) return;
    if (!layout_.splitZone(shown_)) return;
    refreshZones(shown_);
    a11y::announce(this, wxString::Format("Split into %s and %s.", itemText(shown_), itemText(shown_ + 1)));
    zone_->SetFocus();
}

void KeyboardDialog::onJoin() {
    if (!save(shown_)) return;
    if (!layout_.joinZoneWithNext(shown_)) return;
    refreshZones(shown_);
    a11y::announce(this, "Joined. " + itemText(shown_) + ".");
    zone_->SetFocus();
}

bool KeyboardDialog::TransferDataFromWindow() { return save(shown_); }

// ---- Picture and MIDI output --------------------------------------------------------------------

namespace {

// A read-only text field that Tab reaches, so its text can be read. wxTextCtrl leaves those of one line out of the tab
// order on Windows.
class ReadOnlyField : public wxTextCtrl {
public:
    ReadOnlyField(wxWindow* parent, const wxSize& size)
        : wxTextCtrl(parent, wxID_ANY, wxEmptyString, wxDefaultPosition, size, wxTE_READONLY) {}
    bool AcceptsFocusFromKeyboard() const override { return AcceptsFocus(); }
};

}  // namespace

TemplateOptionsDialog::TemplateOptionsDialog(wxWindow* parent, const TemplateOptions& options)
    : wxDialog(parent, wxID_ANY, "Picture and MIDI output"), options_(options) {
    auto* top = new wxBoxSizer(wxVERTICAL);
    auto* grid = new wxFlexGridSizer(2, 6, 10);
    grid->AddGrowableCol(1);
    picture_ = addRow<wxTextCtrl>(this, grid, "Pict&ure:", new ReadOnlyField(this, wxSize(300, -1)));
    grid->AddSpacer(0);
    auto* buttons = new wxBoxSizer(wxHORIZONTAL);
    auto* choose = new wxButton(this, wxID_ANY, "Choose &picture...");
    remove_ = new wxButton(this, wxID_ANY, "&Remove picture");
    buttons->Add(choose, 0, wxRIGHT, 10);
    buttons->Add(remove_);
    grid->Add(buttons);
    grid->AddSpacer(0);
    hideName_ = new wxCheckBox(this, wxID_ANY, "&Hide the template name over the picture");
    hideName_->SetValue(options_.hideName);
    grid->Add(hideName_);
    midiOutput_ = addRow(this, grid, "Send &MIDI from:", new wxChoice(this, wxID_ANY));
    outputNames_ = {"", "usb_priority", "din_priority", "dual"};
    for (const char* label : {"The keyboard's setting", "USB", "The MIDI socket", "Both USB and the MIDI socket"})
        midiOutput_->Append(label);
    auto known = std::find(outputNames_.begin(), outputNames_.end(), options_.midiOutput);
    if (known == outputNames_.end()) {
        outputNames_.push_back(options_.midiOutput);
        midiOutput_->Append(wxString::FromUTF8("As in the template (" + options_.midiOutput + ")"));
        known = outputNames_.end() - 1;
    }
    midiOutput_->SetSelection(static_cast<int>(known - outputNames_.begin()));

    help::set(picture_, "Picture", help::kOptionsPicture);
    help::set(choose, "Choose picture", help::kOptionsChoose);
    help::set(remove_, "Remove picture", help::kOptionsRemove);
    help::set(hideName_, "Hide the template name over the picture", help::kOptionsHideName);
    help::set(midiOutput_, "Send MIDI from", help::kOptionsMidiOutput);
    choose->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { onChoose(); });
    remove_->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        options_.picture.clear();
        showPicture();
        a11y::announce(this, "Picture removed.");
    });

    top->Add(grid, 1, wxEXPAND | wxALL, 10);
    finish(this, top, help::kOptionsDialog);
    showPicture();
    choose->SetFocus();
}

void TemplateOptionsDialog::showPicture() {
    if (options_.picture.empty()) {
        picture_->ChangeValue("None");
    } else if (auto info = dataUrlPictureInfo(options_.picture)) {
        picture_->ChangeValue(wxString::Format("%s, %d by %d pixels", wxString(info->format), info->width, info->height));
    } else {
        picture_->ChangeValue("A picture K-MIDI can't read, kept as it is");
    }
    remove_->Enable(!options_.picture.empty());
}

void TemplateOptionsDialog::onChoose() {
    wxFileDialog dialog(this, "Choose a picture for the template", wxEmptyString, wxEmptyString,
                        "Pictures (*.png;*.jpg;*.jpeg;*.webp)|*.png;*.jpg;*.jpeg;*.webp|All files (*.*)|*.*",
                        wxFD_OPEN | wxFD_FILE_MUST_EXIST);
    if (dialog.ShowModal() != wxID_OK) return;
    std::string path = dialog.GetPath().utf8_string();
    std::ifstream in(std::filesystem::path(std::u8string(path.begin(), path.end())), std::ios::binary);
    std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    auto info = pictureInfo(bytes);
    if (!in.good() && !in.eof()) info.reset();
    if (!info) {
        wxMessageBox(wxString::Format("%s isn't a PNG, JPEG or WebP picture that K-MIDI can read. Choose a picture "
                                      "in one of those formats.",
                                      dialog.GetFilename()),
                     GetTitle(), wxOK | wxICON_WARNING, this);
        return;
    }
    if ((info->width != kPictureWidth || info->height != kPictureHeight) &&
        wxMessageBox(wxString::Format("The picture is %d by %d pixels. Komplete Kontrol expects %d by %d, and "
                                      "stretches other sizes to fit, which may not look right. Use it anyway?",
                                      info->width, info->height, kPictureWidth, kPictureHeight),
                     GetTitle(), wxYES_NO | wxICON_QUESTION, this) != wxYES)
        return;
    options_.picture = pictureDataUrl(bytes, *info);
    showPicture();
    a11y::announce(this, "Picture chosen: " + picture_->GetValue() + ".");
}

TemplateOptions TemplateOptionsDialog::options() const {
    TemplateOptions o = options_;
    o.hideName = hideName_->GetValue();
    if (int i = midiOutput_->GetSelection(); i >= 0 && i < static_cast<int>(outputNames_.size())) o.midiOutput = outputNames_[i];
    return o;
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
    // This sets the range of the values, which must come first: a pitch bend value above 127 would be cut to 127 by the
    // range left from a controller that sends a CC
    updateEnabled();
    cc_->SetValue(main.cc);
    setChannel(channel_, main.channel);
    ringCc_->SetValue(p ? p->ring.cc : 65);
    setChannel(ringChannel_, p ? p->ring.channel : kTemplateChannel);
    minimum_->SetValue(main.minimum);
    maximum_->SetValue(main.maximum);
    invert_->SetValue(p && p->invert);
    swap_->SetValue(p && p->swapTipRing);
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
