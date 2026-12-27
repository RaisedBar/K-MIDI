#include "MainFrame.h"

#include <algorithm>

#include <wx/button.h>
#include <wx/choicdlg.h>
#include <wx/choice.h>
#include <wx/filedlg.h>
#include <wx/filename.h>
#include <wx/menu.h>
#include <wx/msgdlg.h>
#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/spinctrl.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>

#include "Announce.h"
#include "ContextHelp.h"
#include "Kmt.h"
#include "LayoutDialogs.h"
#include "Library.h"
#include "SlotDialog.h"
#include "TableView.h"

using namespace kmidi;

namespace {

enum {
    ID_OpenInstrument = wxID_HIGHEST + 1,
    ID_OpenTemplate,
    ID_Undo,
    ID_Redo,
    ID_AutoLayout,
    ID_PlaceAuto,
    ID_PlaceKnob,
    ID_PlaceButton,
    ID_Edit,
    ID_MoveLeft,
    ID_MoveRight,
    ID_MovePrevPage,
    ID_MoveNextPage,
    ID_SwitchKind,
    ID_Clear,
    ID_AddPage,
    ID_RemoveEmptyPages,
    ID_Channels,
    ID_CopyPages,
    ID_Keyboard,
    ID_Controllers,
    ID_TemplateOptions,
    ID_ContextHelp,
    ID_Shortcuts,
};

const char* const kTemplateWildcard = "Kontrol MIDI templates (*.kmt)|*.kmt|All files (*.*)|*.*";

#ifdef __WXOSX__
// On macOS, Option+arrow keys move by word in text fields, so they aren't menu shortcuts there (which would take
// them from the template name field): the template controls list handles them itself.
const char* const kMoveLeftKey = "";
const char* const kMoveRightKey = "";
const char* const kPrevPageKey = "";
const char* const kNextPageKey = "";
const char* const kRedoKey = "\tCtrl+Shift+Z";  // Cmd+Shift+Z
#else
const char* const kMoveLeftKey = "\tAlt+Left";
const char* const kMoveRightKey = "\tAlt+Right";
const char* const kPrevPageKey = "\tAlt+PgUp";
const char* const kNextPageKey = "\tAlt+PgDn";
const char* const kRedoKey = "\tCtrl+Y";
#endif

wxString u8(const std::string& s) { return wxString::FromUTF8(s); }

wxString rangeText(int minimum, int maximum) { return wxString::Format("%d to %d", minimum, maximum); }

}  // namespace

MainFrame::MainFrame() : wxFrame(nullptr, wxID_ANY, "K-MIDI", wxDefaultPosition, wxSize(1100, 700)) {
    // ---- Menus ----
    auto* fileMenu = new wxMenu;
    fileMenu->Append(ID_OpenInstrument, "&Open instrument...\tCtrl+O",
                     "Open a Cakewalk .ins, Asp .toml or REAPER .reabank file");
    fileMenu->Append(ID_OpenTemplate, "Open &template...\tCtrl+Shift+O", "Open a Kontrol MIDI template (.kmt)");
    fileMenu->AppendSeparator();
    fileMenu->Append(wxID_SAVE, "&Save template\tCtrl+S");
    fileMenu->Append(wxID_SAVEAS, "Save template &as...\tCtrl+Shift+S");
    fileMenu->AppendSeparator();
    fileMenu->Append(wxID_EXIT, "E&xit");

    // Custom IDs, not wxID_UNDO, so the template name field doesn't take the commands for its own undo
    auto* editMenu = new wxMenu;
    editMenu->Append(ID_Undo, "&Undo\tCtrl+Z");
    editMenu->Append(ID_Redo, wxString("&Redo") + kRedoKey);

    auto* controlMenu = new wxMenu;
    controlMenu->Append(ID_PlaceAuto, "&Place parameter\tCtrl+P",
                        "Put the selected parameters on the next empty knobs, or buttons for switches");
    controlMenu->Append(ID_PlaceKnob, "Place parameter on a &knob\tCtrl+K");
    controlMenu->Append(ID_PlaceButton, "Place parameter on a &button\tCtrl+Shift+K");
    controlMenu->AppendSeparator();
    controlMenu->Append(ID_Edit, "&Edit control...\tCtrl+E", "Change the control's label, range and behaviour");
    controlMenu->Append(ID_MoveLeft, wxString("Move &left") + kMoveLeftKey);
    controlMenu->Append(ID_MoveRight, wxString("Move &right") + kMoveRightKey);
    controlMenu->Append(ID_MovePrevPage, wxString("Move to pre&vious page") + kPrevPageKey);
    controlMenu->Append(ID_MoveNextPage, wxString("Move to &next page") + kNextPageKey);
    controlMenu->Append(ID_SwitchKind, "&Switch between knob and button\tCtrl+B");
    controlMenu->Append(ID_Clear, "&Clear control");

    auto* layoutMenu = new wxMenu;
    layoutMenu->Append(ID_AutoLayout, "&Automatic layout\tCtrl+L",
                       "Lay out every parameter again, replacing the current layout");
    layoutMenu->Append(ID_AddPage, "Add &page\tCtrl+Shift+N");
    layoutMenu->Append(ID_RemoveEmptyPages, "&Remove empty pages at the end");
    layoutMenu->AppendSeparator();
    layoutMenu->Append(ID_Channels, "MIDI c&hannels...\tCtrl+Shift+H",
                       "Move each MIDI channel the template sends on to another, with its controls and keys");
    layoutMenu->Append(ID_CopyPages, "&Copy pages for another channel...",
                       "Add copies of pages that send on another MIDI channel, for an instrument with two parts");
    layoutMenu->Append(ID_Keyboard, "&Keyboard zones...",
                       "Split the keyboard into zones, each with its own channel, transposition and colour");
    layoutMenu->Append(ID_Controllers, "&Wheels, touch strip and pedals...",
                       "Set what the wheels, touch strip and pedals send");
    layoutMenu->Append(ID_TemplateOptions, "P&icture and MIDI output...",
                       "Set the template's picture, and which MIDI connection it sends from");

    auto* helpMenu = new wxMenu;
    helpMenu->Append(ID_ContextHelp, "&Help for the current item\tF1",
                     "Describe the control with the focus, its group and the window");
    helpMenu->Append(ID_Shortcuts, "&Keyboard shortcuts\tShift+F1");
    helpMenu->Append(wxID_ABOUT, "&About K-MIDI");

    auto* menuBar = new wxMenuBar;
    menuBar->Append(fileMenu, "&File");
    menuBar->Append(editMenu, "&Edit");
    menuBar->Append(controlMenu, "&Control");
    menuBar->Append(layoutMenu, "&Layout");
    menuBar->Append(helpMenu, "&Help");
    SetMenuBar(menuBar);

    // ---- Template settings ----
    // Each label is created just before its control, which Windows screen readers use as the control's name.
    // VoiceOver doesn't, so each control is also given its name explicitly.
    auto* panel = new wxPanel(this);
    auto* top = new wxBoxSizer(wxVERTICAL);
    auto* fields = new wxBoxSizer(wxHORIZONTAL);
    auto addLabel = [&](const wxString& text) {
        fields->Add(new wxStaticText(panel, wxID_ANY, text), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 6);
    };
    addLabel("Template &name:");
    nameText_ = new wxTextCtrl(panel, wxID_ANY);
    fields->Add(nameText_, 1, wxALIGN_CENTER_VERTICAL | wxRIGHT, 16);
    addLabel("M&IDI channel:");
    channelSpin_ = new wxSpinCtrl(panel, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS,
                                  1, 16, 1);
    fields->Add(channelSpin_, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 16);
    addLabel("C&olour:");
    colourChoice_ = new wxChoice(panel, wxID_ANY);
    fields->Add(colourChoice_, 0, wxALIGN_CENTER_VERTICAL);
    top->Add(fields, 0, wxEXPAND | wxALL, 10);
    a11y::setName(nameText_, "Template name");
    a11y::setName(channelSpin_, "MIDI channel");
    a11y::setName(colourChoice_, "Colour");

    // ---- Parameters (left) and template controls (right) ----
    auto* lists = new wxBoxSizer(wxHORIZONTAL);

    auto* left = new wxBoxSizer(wxVERTICAL);
    left->Add(new wxStaticText(panel, wxID_ANY, "&Parameters:"), 0, wxBOTTOM, 4);
    paramTable_ = new TableView(panel, {{"Parameter", 200}, {"Sends", 90}, {"Range", 80}, {"Placed on", 150}}, true,
                                [this](long row, int column) { return paramText(row, column); }, "Parameters");
    left->Add(paramTable_, 1, wxEXPAND);
    auto* paramButtons = new wxBoxSizer(wxHORIZONTAL);
    auto* placeKnob = new wxButton(panel, ID_PlaceKnob, "Place on a &knob");
    auto* placeButton = new wxButton(panel, ID_PlaceButton, "Place on a b&utton");
    paramButtons->Add(placeKnob, 0, wxRIGHT, 6);
    paramButtons->Add(placeButton);
    left->Add(paramButtons, 0, wxTOP, 6);
    lists->Add(left, 1, wxEXPAND | wxRIGHT, 10);

    auto* right = new wxBoxSizer(wxVERTICAL);
    right->Add(new wxStaticText(panel, wxID_ANY, "&Template controls:"), 0, wxBOTTOM, 4);
    slotTable_ = new TableView(panel, {{"Control", 130}, {"Label", 160}, {"Sends", 180}, {"Settings", 200}}, false,
                               [this](long row, int column) { return slotText(row, column); }, "Template controls");
    right->Add(slotTable_, 1, wxEXPAND);
    auto* slotButtons = new wxBoxSizer(wxHORIZONTAL);
    auto* moveLeft = new wxButton(panel, ID_MoveLeft, "Mo&ve left");
    auto* moveRight = new wxButton(panel, ID_MoveRight, "Move &right");
    auto* switchKind = new wxButton(panel, ID_SwitchKind, "&Switch knob/button");
    auto* edit = new wxButton(panel, ID_Edit, "E&dit...");
    auto* clear = new wxButton(panel, ID_Clear, "Cle&ar");
    for (wxButton* b : {moveLeft, moveRight, switchKind, edit})
        slotButtons->Add(b, 0, wxRIGHT, 6);
    slotButtons->Add(clear);
    right->Add(slotButtons, 0, wxTOP, 6);
    lists->Add(right, 1, wxEXPAND);

    top->Add(lists, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 10);
    panel->SetSizer(top);
    CreateStatusBar();

    // ---- Help (F1) ----
    help::set(this, "K-MIDI", help::kMainWindow);
    help::setGroup({nameText_, channelSpin_, colourChoice_}, "the template settings", help::kTemplateSettings);
    help::set(nameText_, "Template name", help::kTemplateName);
    help::set(channelSpin_, "MIDI channel", help::kMidiChannel);
    help::set(colourChoice_, "Colour", help::kColour);
    help::setGroup({paramTable_, placeKnob, placeButton}, "placing parameters", help::kParameterGroup);
    help::set(paramTable_, "Parameters list", [this] { return selectedParameterHelp() + help::kParameters; });
    help::set(placeKnob, "Place on a knob", help::kPlaceKnob);
    help::set(placeButton, "Place on a button", help::kPlaceButton);
    help::setGroup({slotTable_, moveLeft, moveRight, switchKind, edit, clear}, "arranging the template",
                   help::kControlGroup);
    help::set(slotTable_, "Template controls list", [this] { return selectedSlotHelp() + help::kTemplateControls; });
    help::set(moveLeft, "Move left", help::kMoveLeft);
    help::set(moveRight, "Move right", help::kMoveRight);
    help::set(switchKind, "Switch knob/button", help::kSwitchKind);
    help::set(edit, "Edit", help::kEdit);
    help::set(clear, "Clear", help::kClear);

    // ---- Events ----
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { onOpenInstrument(); }, ID_OpenInstrument);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { onOpenTemplate(); }, ID_OpenTemplate);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { onSave(false); }, wxID_SAVE);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { onSave(true); }, wxID_SAVEAS);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { Close(); }, wxID_EXIT);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { onUndo(false); }, ID_Undo);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { onUndo(true); }, ID_Redo);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { onPlace(std::nullopt); }, ID_PlaceAuto);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { onPlace(ControlKind::Knob); }, ID_PlaceKnob);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { onPlace(ControlKind::Button); }, ID_PlaceButton);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { onEdit(); }, ID_Edit);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { onMove(-1, false); }, ID_MoveLeft);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { onMove(1, false); }, ID_MoveRight);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { onMove(-1, true); }, ID_MovePrevPage);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { onMove(1, true); }, ID_MoveNextPage);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { onSwitchKind(); }, ID_SwitchKind);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { onClear(); }, ID_Clear);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { onAutoLayout(); }, ID_AutoLayout);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { onAddPage(); }, ID_AddPage);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { onRemoveEmptyPages(); }, ID_RemoveEmptyPages);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { onCopyPages(); }, ID_CopyPages);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { onKeyboard(); }, ID_Keyboard);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { onChannels(); }, ID_Channels);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { onControllers(); }, ID_Controllers);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { onTemplateOptions(); }, ID_TemplateOptions);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) {
        wxWindow* focus = wxWindow::FindFocus();
        help::show(focus ? focus : this, this);
    }, ID_ContextHelp);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { help::showShortcuts(this); }, ID_Shortcuts);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) {
        wxMessageBox("K-MIDI " KMIDI_VERSION "\n\nMakes Native Instruments Kontrol S MK3 MIDI templates (.kmt) from "
                     "Cakewalk .ins, Asp .toml and REAPER .reabank instrument definitions.",
                     "About K-MIDI", wxOK | wxICON_INFORMATION, this);
    }, wxID_ABOUT);
    // The buttons send the same commands as the menus
    Bind(wxEVT_BUTTON, [this](wxCommandEvent& e) {
        wxCommandEvent menu(wxEVT_MENU, e.GetId());
        ProcessEvent(menu);
    });

    paramTable_->onActivated = [this] { onPlace(std::nullopt); };
    paramTable_->onKey = [this](const wxKeyEvent& e) { return onParamKey(e); };
    slotTable_->onActivated = [this] { onEdit(); };
    slotTable_->onKey = [this](const wxKeyEvent& e) { return onSlotKey(e); };

    nameText_->Bind(wxEVT_TEXT, [this](wxCommandEvent&) {
        if (updatingFields_) return;
        kmidi::Layout before = layout_;
        layout_.name = nameText_->GetValue().utf8_string();
        recordChange("Change template name", before, selectedSlot(), true);
    });
    channelSpin_->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (updatingFields_ || channelSpin_->GetValue() - 1 == layout_.midiChannel) return;
        kmidi::Layout before = layout_;
        layout_.midiChannel = channelSpin_->GetValue() - 1;
        recordChange("Change MIDI channel", before, selectedSlot(), true);
    });
    colourChoice_->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (updatingFields_) return;
        kmidi::Layout before = layout_;
        int c = colourChoice_->GetSelection();
        if (c < 0 || c >= static_cast<int>(colourNames_.size())) return;
        layout_.colour = colourNames_[c];
        recordChange("Change colour", before, selectedSlot());
    });
    Bind(wxEVT_CLOSE_WINDOW, &MainFrame::onClose, this);

    setLayout(layout_);
    SetStatusText("Open an instrument definition (Ctrl+O) to start.");
    paramTable_->focus();
}

// ---------------------------------------------------------------------------------------------
// Keys in the lists
// ---------------------------------------------------------------------------------------------

bool MainFrame::onSlotKey(const wxKeyEvent& e) {
    int key = e.GetKeyCode();
    int modifiers = e.GetModifiers();
    if (modifiers == wxMOD_NONE && (key == WXK_RETURN || key == WXK_NUMPAD_ENTER)) {
        onEdit();
        return true;
    }
    if (modifiers == wxMOD_NONE && (key == WXK_DELETE || key == WXK_BACK || key == WXK_NUMPAD_DELETE)) {
        onClear();
        return true;
    }
    if (modifiers == wxMOD_ALT) {
        switch (key) {
            case WXK_LEFT: case WXK_NUMPAD_LEFT: onMove(-1, false); return true;
            case WXK_RIGHT: case WXK_NUMPAD_RIGHT: onMove(1, false); return true;
            case WXK_PAGEUP: case WXK_NUMPAD_PAGEUP: onMove(-1, true); return true;
            case WXK_PAGEDOWN: case WXK_NUMPAD_PAGEDOWN: onMove(1, true); return true;
            default: break;
        }
    }
    return false;
}

bool MainFrame::onParamKey(const wxKeyEvent& e) {
    // Enter is handled here rather than relying on the list's activation event, which macOS tables don't send
    if (e.GetModifiers() == wxMOD_NONE && (e.GetKeyCode() == WXK_RETURN || e.GetKeyCode() == WXK_NUMPAD_ENTER)) {
        onPlace(std::nullopt);
        return true;
    }
    return false;
}

// ---------------------------------------------------------------------------------------------
// Opening and saving
// ---------------------------------------------------------------------------------------------

bool MainFrame::confirmDiscard() {
    if (history_.atSaved()) return true;
    int answer = wxMessageBox("Save the changes to this template first?", "K-MIDI",
                              wxYES_NO | wxCANCEL | wxICON_QUESTION, this);
    if (answer == wxCANCEL) return false;
    if (answer == wxYES) return onSave(false);
    return true;
}

void MainFrame::onOpenInstrument() {
    if (!confirmDiscard()) return;
    wxFileDialog dialog(this, "Open instrument definition", wxEmptyString, wxEmptyString, kInstrumentWildcard,
                        wxFD_OPEN | wxFD_FILE_MUST_EXIST);
    if (dialog.ShowModal() == wxID_OK) openInstrumentFile(dialog.GetPath());
}

void MainFrame::openInstrumentFile(const wxString& path) {
    std::string utf8Path = path.utf8_string();
    std::vector<Instrument> instruments;
    try {
        instruments = loadInstrumentFile(utf8Path);
    } catch (const std::exception& e) {
        wxMessageBox(u8(e.what()), "Can't open instrument", wxOK | wxICON_ERROR, this);
        return;
    }
    if (instruments.empty()) {
        wxMessageBox("This file doesn't define any instruments.", "Can't open instrument", wxOK | wxICON_ERROR, this);
        return;
    }

    // An .ins file usually defines many instruments
    Instrument chosen = instruments.front();
    if (instruments.size() > 1) {
        wxArrayString names;
        for (const Instrument& i : instruments) names.Add(u8(i.name));
        wxSingleChoiceDialog choose(this, "Which instrument do you want to make a template for?", "Choose instrument",
                                    names);
        if (choose.ShowModal() != wxID_OK) return;
        chosen = instruments[choose.GetSelection()];
    }

    if (chosen.isVirtual()) {
        std::vector<std::string> unknown;
        auto resolved = resolveFromLibrary(chosen, librarySearchDirs(utf8Path), &unknown);
        if (!resolved) {
            wxMessageBox(u8(chosen.name + " is based on " + chosen.basedOn +
                            ", which isn't in this folder or an Asp instruments folder. Choose the file that "
                            "defines " + chosen.basedOn + "."),
                         "Find base instrument", wxOK | wxICON_INFORMATION, this);
            wxFileDialog dialog(this, u8("Find " + chosen.basedOn), wxFileName(path).GetPath(), wxEmptyString,
                                kInstrumentWildcard, wxFD_OPEN | wxFD_FILE_MUST_EXIST);
            if (dialog.ShowModal() != wxID_OK) return;
            try {
                for (const Instrument& base : loadInstrumentFile(dialog.GetPath().utf8_string()))
                    if (!base.isVirtual() && lower(trim(base.name)) == lower(trim(chosen.basedOn)))
                        resolved = resolveVirtual(chosen, base, &unknown);
            } catch (const std::exception& e) {
                wxMessageBox(u8(e.what()), "Can't open instrument", wxOK | wxICON_ERROR, this);
                return;
            }
            if (!resolved) {
                wxMessageBox(u8("That file doesn't define " + chosen.basedOn + "."), "Can't open instrument",
                             wxOK | wxICON_ERROR, this);
                return;
            }
        }
        if (!unknown.empty()) {
            std::string list;
            for (const std::string& name : unknown) list += "\n" + name;
            wxMessageBox(u8("These macros name parameters that " + chosen.basedOn +
                            " doesn't have, so they were left out:" + list),
                         "Unknown macros", wxOK | wxICON_WARNING, this);
        }
        chosen = *resolved;
    }

    templatePath_.clear();
    setInstrument(chosen);
    setLayout(autoLayout(chosen));

    int ccs = 0, others = 0, placed = 0;
    for (const Parameter& p : chosen.parameters) {
        (canAssign(p) ? ccs : others)++;
        if (layout_.find(p.ref())) ++placed;
    }
    wxString notes = chosen.notes.empty()
                         ? wxString()
                         : wxString::Format(" Its %zu named notes are at the end of the parameters list.",
                                            chosen.notes.size());
    if (ccs == 0 && !instrument_.presets.empty())
        say(wxString::Format("Opened %s: it has %zu presets and no controllers, so program change controls were "
                             "placed.",
                             u8(instrument_.name), instrument_.presets.size()) + notes);
    else
        say(wxString::Format("Opened %s: %d controllers placed on %zu pages.", u8(instrument_.name), placed,
                             layout_.pages.size()) + notes);
    if (others > 0)
        SetStatusText(wxString::Format("%d CCs. %d RPNs and NRPNs are listed but can't be placed: Kontrol S MK3 "
                                       "templates only send CCs.", ccs, others));
    paramTable_->focus();
}

void MainFrame::onOpenTemplate() {
    if (!confirmDiscard()) return;
    wxFileDialog dialog(this, "Open MIDI template", wxEmptyString, wxEmptyString, kTemplateWildcard,
                        wxFD_OPEN | wxFD_FILE_MUST_EXIST);
    if (dialog.ShowModal() == wxID_OK) openTemplateFile(dialog.GetPath());
}

void MainFrame::openTemplateFile(const wxString& path) {
    try {
        kmidi::Layout layout = loadKmt(path.utf8_string());
        templatePath_ = path;
        setLayout(layout);
        say(wxString::Format("Opened template %s with %zu pages.", u8(layout_.name), layout_.pages.size()));
        if (instrument_.parameters.empty())
            SetStatusText("To place more parameters, open the template's instrument first, then the template.");
    } catch (const std::exception& e) {
        wxMessageBox(u8(e.what()), "Can't open template", wxOK | wxICON_ERROR, this);
    }
}

bool MainFrame::onSave(bool saveAs) {
    wxString path = templatePath_;
    if (saveAs || path.empty()) {
        wxString name = u8(layout_.name);
        for (wxChar bad : wxString("\\/:*?\"<>|")) name.Replace(wxString(bad), "-");
        wxFileDialog dialog(this, "Save MIDI template", wxEmptyString, name + ".kmt", kTemplateWildcard,
                            wxFD_SAVE | wxFD_OVERWRITE_PROMPT);
        if (dialog.ShowModal() != wxID_OK) return false;
        path = dialog.GetPath();
        if (wxFileName(path).GetExt().empty()) path += ".kmt";
    }
    std::vector<std::string> warnings;
    try {
        saveKmt(path.utf8_string(), layout_, instrument_, &warnings);
    } catch (const std::exception& e) {
        wxMessageBox(u8(e.what()), "Can't save template", wxOK | wxICON_ERROR, this);
        return false;
    }
    templatePath_ = path;
    history_.markSaved();
    updateState();
    if (!warnings.empty()) {
        wxString text = "The template was saved, but:";
        for (const std::string& w : warnings) text += "\n" + u8(w);
        wxMessageBox(text, "Saved with warnings", wxOK | wxICON_WARNING, this);
    } else {
        say("Saved " + wxFileName(path).GetFullName());
    }
    SetStatusText("Saved " + path);
    return true;
}

void MainFrame::onClose(wxCloseEvent& event) {
    if (event.CanVeto() && !history_.atSaved() &&
        wxMessageBox("Save changes to this template?", "Save changes", wxYES_NO | wxICON_QUESTION, this) == wxYES &&
        !onSave(false)) {
        event.Veto();
        return;
    }
    Destroy();
}

// ---------------------------------------------------------------------------------------------
// Undo
// ---------------------------------------------------------------------------------------------

void MainFrame::recordChange(const std::string& description, const kmidi::Layout& before,
                             std::optional<SlotId> selection, bool merge) {
    history_.record(description, before, selection, merge);
    updateState();
}

void MainFrame::onUndo(bool redo) {
    if (redo ? !history_.canRedo() : !history_.canUndo()) {
        say(redo ? "Nothing to redo." : "Nothing to undo.");
        return;
    }
    std::string description = redo ? history_.redoDescription() : history_.undoDescription();
    HistoryEntry entry = redo ? history_.redo(layout_, selectedSlot()) : history_.undo(layout_, selectedSlot());
    layout_ = entry.layout;
    refreshAll();
    // The selection goes back to where it was, without moving the focus (which may be in the name field)
    if (entry.selection) selectSlot(*entry.selection, false);
    updateState();
    say(u8((redo ? "Redo " : "Undo ") + description));
}

// ---------------------------------------------------------------------------------------------
// Editing the layout
// ---------------------------------------------------------------------------------------------

void MainFrame::onAutoLayout() {
    if (instrument_.parameters.empty()) {
        wxMessageBox("Open an instrument first.", "Automatic layout", wxOK | wxICON_INFORMATION, this);
        return;
    }
    if (wxMessageBox("Replace the whole layout with the automatic one? You can undo this.", "Automatic layout",
                     wxYES_NO | wxICON_QUESTION, this) != wxYES)
        return;
    kmidi::Layout before = layout_;
    auto selection = selectedSlot();
    layout_ = layOutAgain(layout_, instrument_);
    refreshAll();
    recordChange("Automatic layout", before, selection);
    say("Laid out again.");
}

void MainFrame::onPlace(std::optional<ControlKind> kind) {
    std::vector<const Parameter*> parameters = selectedParameters();
    if (parameters.empty()) {
        say("Select a parameter in the parameters list first.");
        return;
    }
    kmidi::Layout before = layout_;
    std::optional<SlotId> from = selectedSlot();
    SlotId start = from.value_or(SlotId{0, ControlKind::Knob, 0});
    std::optional<SlotId> last;
    std::vector<std::string> refused;
    std::vector<std::string> placedNames;
    wxString placedText;
    bool refusedNote = false;
    for (const Parameter* p : parameters) {
        if (!canAssign(*p)) {
            refused.push_back(std::string(kindName(p->kind)) + " " + std::to_string(p->number) + " " + p->name);
            continue;
        }
        if (p->kind == ParamKind::Program) {
            // A pair of buttons to step down and up, unless a kind of control was asked for
            SlotId id;
            ControlKind k = kind.value_or(ControlKind::Button);
            SlotId startAt = start.kind == k ? start : SlotId{start.page, k, 0};
            if (!kind) {
                std::vector<SlotId> earlier = layout_.findAll(p->ref());
                id = layout_.assignProgramButtons(*p, startAt);
                SlotId down = id;
                for (SlotId placed : layout_.findAll(p->ref()))
                    if (placed != id && std::find(earlier.begin(), earlier.end(), placed) == earlier.end()) down = placed;
                placedText = u8("Buttons to step down and up through the programs are on " + describe(down) + " and " +
                                describe(id) + ".");
            } else {
                id = layout_.assignNext(*p, k, startAt);
                layout_.at(id).label = k == ControlKind::Knob ? "Program" : "Program +";
                placedText = u8("Program change is on " + describe(id) + ".");
            }
            start = id;
            last = id;
            placedNames.push_back(p->name);
            continue;
        }
        if (p->kind == ParamKind::Note) {
            if (kind == ControlKind::Knob) {
                refusedNote = true;
                continue;
            }
            SlotId id = layout_.assignNext(*p, ControlKind::Button,
                                           start.kind == ControlKind::Button ? start
                                                                             : SlotId{start.page, ControlKind::Button, 0});
            start = id;
            last = id;
            placedNames.push_back(p->name);
            placedText = p->pitch >= 0
                             ? u8(p->name + " is on " + describe(id) + ".")
                             : u8("A button that plays middle C is on " + describe(id) + ". Edit it to choose the note.");
            continue;
        }
        ControlKind k = kind.value_or(isToggle(*p) || p->exactValues ? ControlKind::Button : ControlKind::Knob);
        SlotId id = layout_.assignNext(*p, k, start.kind == k ? start : SlotId{start.page, k, 0});
        start = id;
        last = id;
        placedNames.push_back(p->name);
        placedText = u8(p->name + " is on " + describe(id) + ".");
        if (p->exactValues) {
            if (layout_.at(id).mode == ButtonMode::Trigger && k == ControlKind::Button)
                placedText += wxString::Format(" It sends bank number %d. Edit it to choose another.",
                                               layout_.at(id).maximum);
            placedText += " The bank changes at the next program change.";
        }
    }
    if (last) {
        refreshAll();
        selectSlot(*last, false);
        recordChange(placedNames.size() == 1 ? "Place " + placedNames.front()
                                              : "Place " + std::to_string(placedNames.size()) + " parameters",
                     before, from);
        say(placedNames.size() == 1 ? placedText : wxString::Format("Placed %zu parameters.", placedNames.size()));
    }
    if (refusedNote) say("Only buttons can play notes. Press Enter or Ctrl+Shift+K to place a note on a button.");
    if (!refused.empty()) {
        wxString text = "Kontrol S MK3 templates can only send CCs, program changes and notes, so these weren't "
                        "placed:";
        for (const std::string& r : refused) text += "\n" + u8(r);
        wxMessageBox(text, "Can't place parameter", wxOK | wxICON_INFORMATION, this);
    }
}

void MainFrame::onEdit() {
    auto id = selectedSlot();
    if (!id) return;
    const Slot& slot = layout_.at(*id);
    if (slot.empty()) {
        say("This control is empty. Place a parameter on it first.");
        return;
    }
    if (!slot.editable()) {
        say("K-MIDI can't edit this control, so it is kept as it was in the template. You can move or clear it.");
        return;
    }
    SlotDialog dialog(this, *id, slot, instrument_.find(*slot.param), layout_.midiChannel,
                      instrument_.notes);
    if (dialog.ShowModal() != wxID_OK || dialog.slot() == slot) return;
    kmidi::Layout before = layout_;
    layout_.at(*id) = dialog.slot();
    refreshAll();
    selectSlot(*id, true);
    recordChange("Edit " + before.at(*id).label, before, id);
}

void MainFrame::onMove(int delta, bool byPage) {
    auto id = selectedSlot();
    if (!id) return;
    if (layout_.at(*id).empty()) {
        say("This control is empty.");
        return;
    }
    kmidi::Layout before = layout_;
    auto to = byPage ? layout_.moveToPage(*id, delta) : layout_.move(*id, delta);
    if (!to) {
        say(byPage ? "Already on the first page." : "Already the first control.");
        return;
    }
    refreshAll();
    selectSlot(*to, true);
    std::string label = layout_.at(*to).label;
    recordChange(byPage ? "Move " + label + (delta < 0 ? " to the previous page" : " to the next page")
                        : "Move " + label + (delta < 0 ? " left" : " right"),
                 before, id);
}

void MainFrame::onSwitchKind() {
    auto id = selectedSlot();
    if (!id) return;
    kmidi::Layout before = layout_;
    if (!layout_.at(*id).empty() && !layout_.at(*id).editable()) {
        say("K-MIDI can't change this control, which is kept as it was in the template.");
        return;
    }
    if (layout_.at(*id).param && layout_.at(*id).param->kind == ParamKind::Note) {
        say("Only buttons can play notes, so this button can't become a knob.");
        return;
    }
    auto to = layout_.switchKind(*id, instrument_);
    if (!to) {
        say("This control is empty.");
        return;
    }
    refreshAll();
    selectSlot(*to, true);
    recordChange("Switch " + layout_.at(*to).label + (to->kind == ControlKind::Knob ? " to a knob" : " to a button"),
                 before, id);
}

void MainFrame::onClear() {
    auto id = selectedSlot();
    if (!id || layout_.at(*id).empty()) return;
    kmidi::Layout before = layout_;
    std::string label = layout_.at(*id).label;
    layout_.clear(*id);
    refreshAll();
    selectSlot(*id, true);
    recordChange("Clear " + label, before, id);
    say(u8("Cleared " + label));
}

void MainFrame::onAddPage() {
    kmidi::Layout before = layout_;
    auto selection = selectedSlot();
    layout_.addPage();
    refreshAll();
    selectSlot({static_cast<int>(layout_.pages.size()) - 1, ControlKind::Knob, 0}, true);
    recordChange("Add page", before, selection);
    say(wxString::Format("Added page %zu.", layout_.pages.size()));
}

void MainFrame::onRemoveEmptyPages() {
    kmidi::Layout before = layout_;
    auto selection = selectedSlot();
    layout_.removeEmptyTrailingPages();
    size_t removed = before.pages.size() - layout_.pages.size();
    if (removed) {
        refreshAll();
        recordChange("Remove empty pages", before, selection);
    }
    say(wxString::Format("Removed %zu pages. There are %zu.", removed, layout_.pages.size()));
}

void MainFrame::onCopyPages() {
    CopyPagesDialog dialog(this, static_cast<int>(layout_.pages.size()), layout_.midiChannel);
    if (dialog.ShowModal() != wxID_OK) return;
    kmidi::Layout before = layout_;
    auto selection = selectedSlot();
    int first = layout_.copyPages(dialog.firstPage(), dialog.lastPage(), dialog.channel());
    int count = static_cast<int>(layout_.pages.size()) - first;
    refreshAll();
    selectSlot({first, ControlKind::Knob, 0}, true);
    recordChange("Copy pages for channel " + std::to_string(dialog.channel() + 1), before, selection);
    say(wxString::Format("Added %d pages, %d to %d, sending on channel %d.", count, first + 1, first + count,
                         dialog.channel() + 1));
}

void MainFrame::onKeyboard() {
    KeyboardDialog dialog(this, layout_);
    if (dialog.ShowModal() != wxID_OK) return;
    kmidi::Layout changed = layout_;
    dialog.apply(changed);
    if (changed.zones == layout_.zones) return;
    kmidi::Layout before = layout_;
    layout_.zones = changed.zones;
    recordChange("Change keyboard zones", before, selectedSlot());
    say(u8(keyboardText()));
}

void MainFrame::onChannels() {
    ChannelsDialog dialog(this, layout_);
    if (dialog.ShowModal() != wxID_OK) return;
    std::map<int, int> changes = dialog.changes();
    if (changes.empty()) return;
    kmidi::Layout before = layout_;
    auto selection = selectedSlot();
    remapChannels(layout_, changes);
    refreshAll();
    if (selection) selectSlot(*selection, false);
    recordChange("Change MIDI channels", before, selection);
    wxString text;
    for (const auto& [from, to] : changes)
        text += wxString::Format("%s %d moved to %d", text.empty() ? "Channel" : ", channel", from + 1, to + 1);
    say(text + wxString::Format(". The template's channel is %d.", layout_.midiChannel + 1));
}

void MainFrame::onControllers() {
    Controllers current = readControllers(layout_);
    ControllersDialog dialog(this, current, layout_.midiChannel);
    if (dialog.ShowModal() != wxID_OK || dialog.controllers() == current) return;
    kmidi::Layout before = layout_;
    setControllers(layout_, dialog.controllers());
    recordChange("Change wheels, touch strip and pedals", before, selectedSlot());
    say("The wheels, touch strip and pedals are changed.");
}

void MainFrame::onTemplateOptions() {
    TemplateOptions current = readOptions(layout_);
    TemplateOptionsDialog dialog(this, current);
    if (dialog.ShowModal() != wxID_OK || dialog.options() == current) return;
    kmidi::Layout before = layout_;
    setOptions(layout_, dialog.options());
    recordChange("Change picture and MIDI output", before, selectedSlot());
    say("The picture and MIDI output are changed.");
}

std::string MainFrame::keyboardText() const {
    auto channel = [this](int c) { return std::to_string(layout_.channelOf(c) + 1); };
    if (layout_.zones.size() == 1) return "The whole keyboard sends on channel " + channel(layout_.zones[0].channel) + ".";
    std::string text = "The keyboard has " + std::to_string(layout_.zones.size()) + " zones:";
    int lowest = 0;
    for (const KeyZone& zone : layout_.zones) {
        text += " " + noteName(lowest) + " to " + noteName(zone.highestKey) + " on channel " + channel(zone.channel);
        if (zone.transpose)
            text += std::string(", transposed ") + (zone.transpose > 0 ? "up " : "down ") +
                    std::to_string(std::abs(zone.transpose));
        text += std::string(zone.disabled ? " (turned off)" : "") + ",";
        lowest = zone.highestKey + 1;
    }
    text.back() = '.';
    return text;
}

wxString MainFrame::selectedParameterHelp() const {
    std::vector<const Parameter*> parameters = selectedParameters();
    if (parameters.size() > 1) return wxString::Format("%zu parameters are selected.\n", parameters.size());
    if (parameters.empty()) return instrument_.parameters.empty() ? "Open an instrument to list its parameters.\n" : "";
    const Parameter& p = *parameters.front();
    if (p.kind == ParamKind::Program) {
        wxString text = "Program change selects the instrument's presets. Enter or Ctrl+P places a pair of buttons, "
                        "one stepping down through the programs and one stepping up. Ctrl+K places a knob that "
                        "chooses any program, and Ctrl+Shift+K one button that steps up. It can be placed on as "
                        "many controls as you like.";
        auto places = layout_.findAll(p.ref());
        text += places.empty() ? wxString(" It isn't placed.")
                               : wxString::Format(" It is on %zu controls.", places.size());
        return text + "\n";
    }
    if (p.kind == ParamKind::Note && p.pitch >= 0) {
        wxString places = placesText(p);
        return wxString::Format("%s is one of the instrument's notes: %s. Enter, Ctrl+P or Ctrl+Shift+K places a "
                                "button that plays it while held. Only buttons play notes. ",
                                u8(p.name), u8(noteDescription(p.pitch))) +
               (places.empty() ? wxString("It isn't placed.") : "It is on " + places + ".") + "\n";
    }
    if (p.kind == ParamKind::Note) {
        wxString text = "Note places a button that plays a note, for instruments that do something when a note is "
                        "played, such as a drum or a key switch. Enter, Ctrl+P or Ctrl+Shift+K places a button that "
                        "plays middle C; edit it to choose the note and velocity. Only buttons play notes, and "
                        "notes can be on as many buttons as you like.";
        auto places = layout_.findAll(p.ref());
        text += places.empty() ? wxString(" It isn't placed.")
                               : wxString::Format(" It is on %zu buttons.", places.size());
        return text + "\n";
    }
    wxString text = wxString::Format("%s sends %s", u8(p.name), u8(sendsText(p.ref())));
    if (p.valueNames.empty()) {
        text += ", " + rangeText(p.minimum, p.maximum) + ".";
    } else {
        text += ". Its values are:";
        for (const auto& [value, name] : p.valueNames)
            text += wxString::Format(" %d %s,", value, u8(name));
        text.RemoveLast();
        text += ".";
    }
    if (p.exactValues)
        text += " It chooses the bank that the next program change takes its program from, so place program change as "
                "well. Enter or Ctrl+P places a button that steps through the banks, or sends one bank's number if the "
                "numbers aren't evenly spaced. It can be placed on as many controls as you like.";
    if (!canAssign(p))
        text += " It can't be placed: Kontrol S MK3 templates only send CCs, program changes and notes.";
    else if (layout_.find(p.ref()))
        text += " It is on " + placesText(p) + ".";
    else
        text += " It isn't placed.";
    return text + "\n";
}

wxString MainFrame::selectedSlotHelp() const {
    auto id = selectedSlot();
    if (!id) return {};
    const Slot& slot = layout_.at(*id);
    wxString where = u8(describe(*id));
    if (slot.empty())
        return where + " is empty. To use it, select a parameter in the parameters list and place it here.\n";
    if (!slot.editable())
        return wxString::Format("%s, labelled %s, is kept as it was in the template: K-MIDI can't edit it, but you can "
                                "move or clear it.\n",
                                where, u8(slot.label));
    return wxString::Format("%s, labelled %s, sends %s. %s.\n", where, u8(slot.label), slotParameterText(slot),
                            slotSettingsText(*id, slot));
}

// ---------------------------------------------------------------------------------------------
// Showing the layout
// ---------------------------------------------------------------------------------------------

void MainFrame::setInstrument(const Instrument& instrument) {
    instrument_ = instrument;
    instrument_.parameters = offeredParameters(instrument);
    paramTable_->setRowCount(static_cast<long>(instrument_.parameters.size()));
    paramTable_->refreshAll();
    if (!instrument_.parameters.empty()) paramTable_->selectRow(0);
}

void MainFrame::setLayout(const kmidi::Layout& layout) {
    layout_ = layout;
    history_.clear();
    refreshAll();
    if (!slotRows_.empty()) selectSlot(slotRows_.front(), false);
    updateState();
}

void MainFrame::refreshAll() {
    refreshTemplateFields();
    paramTable_->refreshAll();
    refreshSlots();
}

void MainFrame::refreshTemplateFields() {
    updatingFields_ = true;
    // ChangeValue keeps the cursor where it is when the text hasn't changed
    if (nameText_->GetValue() != u8(layout_.name)) nameText_->ChangeValue(u8(layout_.name));
    channelSpin_->SetValue(layout_.midiChannel + 1);
    std::vector<std::string> names = colourChoices(layout_.colour);
    if (names != colourNames_) {
        colourNames_ = names;
        colourChoice_->Clear();
        for (const std::string& c : colourNames_) colourChoice_->Append(u8(colourLabel(c)));
    }
    colourChoice_->SetSelection(static_cast<int>(
        std::find(colourNames_.begin(), colourNames_.end(), layout_.colour) - colourNames_.begin()));
    updatingFields_ = false;
}

void MainFrame::refreshSlots() {
    slotRows_.clear();
    for (int p = 0; p < static_cast<int>(layout_.pages.size()); ++p)
        for (ControlKind kind : {ControlKind::Knob, ControlKind::Button})
            for (int i = 0; i < kControlsPerRow; ++i) slotRows_.push_back({p, kind, i});
    if (slotTable_->rowCount() != static_cast<long>(slotRows_.size()))
        slotTable_->setRowCount(static_cast<long>(slotRows_.size()));
    slotTable_->refreshAll();
}

wxString MainFrame::paramText(long row, int column) const {
    if (row < 0 || row >= static_cast<long>(instrument_.parameters.size())) return {};
    const Parameter& p = instrument_.parameters[row];
    switch (column) {
        case 0: return u8(p.name);
        case 1: return u8(parameterSendsText(p));
        case 2:
            if (p.pitch >= 0) return {};
            return p.valueNames.empty() ? rangeText(p.minimum, p.maximum)
                                        : wxString::Format("%zu values", p.valueNames.size());
        case 3:
            if (!canAssign(p)) return "Can't be sent";
            return placesText(p);
        default: return {};
    }
}

wxString MainFrame::slotText(long row, int column) const {
    if (row < 0 || row >= static_cast<long>(slotRows_.size())) return {};
    SlotId id = slotRows_[row];
    if (id.page >= static_cast<int>(layout_.pages.size())) return {};
    const Slot& slot = layout_.at(id);
    switch (column) {
        case 0: return u8(describe(id));
        case 1: return slot.empty() ? wxString() : u8(slot.label);
        case 2: return slotParameterText(slot);
        case 3: return slotSettingsText(id, slot);
        default: return {};
    }
}

// A button's colour in its Settings column: "Mint", "light orange", "the keyboard's default colour"
static wxString buttonColourText(const std::string& colour) {
    return colour.empty() ? wxString("the keyboard's default colour") : wxString::FromUTF8(colourLabel(colour));
}

wxString MainFrame::slotParameterText(const Slot& slot) const {
    if (slot.empty()) {
        int cc = blankCc(slot);
        return cc < 0 ? wxString("Empty") : wxString::Format("Empty (sends CC %d, as in the template)", cc);
    }
    if (!slot.editable()) return "Kept from the template";
    wxString text = u8(sendsText(*slot.param));
    if (slot.param->kind == ParamKind::Note) {
        auto named = instrument_.notes.find(slot.pitch);
        wxString name = named != instrument_.notes.end() && named->second != slot.label
                            ? u8(", " + named->second)
                            : wxString();
        text = wxString::Format("Note %s (%d)%s, velocity %d", u8(noteName(slot.pitch)), slot.pitch, name,
                                slot.velocity);
    }
    else if (const Parameter* p = instrument_.find(*slot.param))
        if (p->name != slot.label && p->kind != ParamKind::Program) text += u8(" (" + p->name + ")");
    if (slot.channel != kTemplateChannel) text += wxString::Format(", channel %d", slot.channel + 1);
    return text;
}

wxString MainFrame::placesText(const Parameter& parameter) const {
    wxString text;
    for (SlotId id : layout_.placesOf(parameter)) {
        if (!text.empty()) text += "; ";
        wxString place = u8(describe(id));
        if (!text.empty()) place.MakeLower();
        text += place;
        int channel = layout_.at(id).channel;
        if (channel != kTemplateChannel) text += wxString::Format(" (channel %d)", channel + 1);
    }
    return text;
}

wxString MainFrame::slotSettingsText(SlotId id, const Slot& slot) const {
    if (slot.empty()) return {};
    if (!slot.editable()) return "Can't be edited";
    if (id.kind == ControlKind::Knob) {
        wxString display;
        if (!slot.otherDisplay.empty())
            display = u8(", shown as " + slot.otherDisplay);
        else if (slot.display != KnobDisplay::Integer)
            display = ", " + wxString(knobDisplayInfo(slot.display).label).Lower();
        if (slot.knobMode != KnobMode::Absolute)
            return wxString::Format("Sends changes (%s) by %d", slot.knobMode == KnobMode::Relative ? "relative"
                                                                                                    : "relative offset",
                                    slot.step) + display;
        return rangeText(slot.minimum, slot.maximum) + display;
    }
    switch (slot.mode) {
        case ButtonMode::Increment:
            if (slot.step < 0)
                return wxString::Format("Steps down from %d to %d by %d%s, %s", slot.maximum, slot.minimum, -slot.step,
                                        slot.wrap ? " and wraps" : "", buttonColourText(slot.colour));
            return wxString::Format("Steps %d to %d by %d%s, %s", slot.minimum, slot.maximum, slot.step,
                                    slot.wrap ? " and wraps" : "", buttonColourText(slot.colour));
        case ButtonMode::Trigger: return wxString::Format("Sends %d, %s", slot.maximum, buttonColourText(slot.colour));
        case ButtonMode::Gate:
            return wxString::Format("%d while held, %d when released, %s", slot.maximum, slot.minimum, buttonColourText(slot.colour));
        case ButtonMode::Toggle: break;
    }
    return wxString::Format("Toggles %d and %d, %s", slot.minimum, slot.maximum, buttonColourText(slot.colour));
}

void MainFrame::selectSlot(SlotId id, bool focus) {
    for (size_t row = 0; row < slotRows_.size(); ++row) {
        if (!(slotRows_[row] == id)) continue;
        slotTable_->selectRow(static_cast<long>(row));
        if (focus) slotTable_->focus();
        return;
    }
}

std::optional<SlotId> MainFrame::selectedSlot() const {
    long row = slotTable_->selectedRow();
    if (row < 0 || row >= static_cast<long>(slotRows_.size())) return std::nullopt;
    return slotRows_[row];
}

std::vector<const Parameter*> MainFrame::selectedParameters() const {
    std::vector<const Parameter*> result;
    for (long row : paramTable_->selectedRows())
        if (row < static_cast<long>(instrument_.parameters.size())) result.push_back(&instrument_.parameters[row]);
    return result;
}

void MainFrame::updateState() {
    wxString title = "K-MIDI";
    if (!layout_.name.empty())
        title = u8(layout_.name) + (history_.atSaved() ? "" : " (changed)") + " - " + title;
    SetTitle(title);

    if (wxMenuBar* bar = GetMenuBar()) {
        wxString undo = history_.canUndo() ? "&Undo " + u8(history_.undoDescription()) : wxString("&Undo");
        wxString redo = history_.canRedo() ? "&Redo " + u8(history_.redoDescription()) : wxString("&Redo");
        // A "&" in a label would be read as an access key, so it is doubled
        auto escape = [](wxString s, size_t keep) {
            wxString head = s.Left(keep), tail = s.Mid(keep);
            tail.Replace("&", "&&");
            return head + tail;
        };
        bar->SetLabel(ID_Undo, escape(undo, 5) + "\tCtrl+Z");
        bar->SetLabel(ID_Redo, escape(redo, 5) + kRedoKey);
        // Undo and Redo stay enabled, so pressing them with nothing to do says so rather than doing nothing
    }
}

void MainFrame::say(const wxString& text) {
    SetStatusText(text);
    a11y::announce(this, text);
}
