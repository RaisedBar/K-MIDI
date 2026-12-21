#include "LayoutDialogs.h"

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
Control* addRow(wxWindow* parent, wxFlexGridSizer* grid, const wxString& text, Control* control) {
    auto* label = new wxStaticText(parent, wxID_ANY, text);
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
        splitKey_->Append(wxString::Format("%s, note %d%s", noteName(key), key, key == 60 ? ", middle C" : ""));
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
