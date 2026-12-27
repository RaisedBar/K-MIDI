// Tests of the main window and dialogs. They are made but never shown: their controls are set, sent the events a user
// would cause, and the result read back.
#include <cstdio>
#include <vector>

#include <wx/app.h>
#include <wx/choice.h>
#include <wx/frame.h>
#include <wx/init.h>
#include <wx/listctrl.h>
#include <wx/menu.h>
#include <wx/spinctrl.h>

#include "ContextHelp.h"
#include "Kmt.h"
#include "LayoutDialogs.h"
#include "MainFrame.h"
#include "SlotDialog.h"

using namespace kmidi;

static int g_failures = 0, g_checks = 0;
#define CHECK(cond)                                                       \
    do {                                                                  \
        ++g_checks;                                                       \
        if (!(cond)) {                                                    \
            ++g_failures;                                                 \
            std::printf("FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        }                                                                 \
    } while (0)

// The dialog's controls of a type, in the order they were made
template <typename Control>
static std::vector<Control*> controlsOf(wxWindow& dialog) {
    std::vector<Control*> found;
    for (wxWindow* child : dialog.GetChildren())
        if (auto* control = dynamic_cast<Control*>(child)) found.push_back(control);
    return found;
}

static void choose(wxChoice* choice, int item) {
    choice->SetSelection(item);
    wxCommandEvent event(wxEVT_CHOICE, choice->GetId());
    event.SetEventObject(choice);
    choice->ProcessWindowEvent(event);
}

// Looking through the controllers must not change any of them
static void testControllersUnchanged() {
    Controllers original = readControllers(Layout{});
    ControllersDialog dialog(nullptr, original, 0);
    wxChoice* controller = controlsOf<wxChoice>(dialog).front();
    for (int item : {1, 0, 3, 0, 4, 2, 0, 6, 5, 0, 1}) choose(controller, item);
    CHECK(static_cast<wxDialog&>(dialog).TransferDataFromWindow());
    CHECK(dialog.controllers().pitchWheel.maximum == 16383);
    CHECK(dialog.controllers() == original);
}

static void testNoteNames() {
    Slot slot = makeSlot(noteParameter(), ControlKind::Button);
    slot.pitch = 36;
    SlotDialog dialog(nullptr, {0, ControlKind::Button, 0}, slot, nullptr, 0, {{36, "Bass Drum"}});
    wxChoice* note = controlsOf<wxChoice>(dialog).at(1);
    CHECK(note->GetStringSelection() == "C1, note 36, Bass Drum");
    CHECK(note->GetString(60) == "C3, note 60, middle C");
    CHECK(static_cast<wxDialog&>(dialog).TransferDataFromWindow());
    CHECK(dialog.slot() == slot);
}

// Every control Tab can reach has help of its own for F1
static void checkHelp(wxDialog& dialog) {
    int controls = 0;
    for (wxWindow* child : dialog.GetChildren()) {
        if (!child->AcceptsFocusFromKeyboard()) continue;
        ++controls;
        const wxString text = help::compose(child);
        const bool good = !text.Contains("No help is available") && text.length() > 200;
        CHECK(good);
        if (!good) std::printf("  in %s: %s\n", dialog.GetTitle().utf8_string().c_str(), text.utf8_string().c_str());
    }
    CHECK(controls > 2);
}

static void testDialogHelp() {
    Layout layout;
    ChannelsDialog channels(nullptr, layout);
    CopyPagesDialog copy(nullptr, 3, 0);
    KeyboardDialog keyboard(nullptr, layout);
    ControllersDialog controllers(nullptr, readControllers(layout), 0);
    TemplateOptionsDialog options(nullptr, readOptions(layout));
    SlotDialog note(nullptr, {0, ControlKind::Button, 0}, makeSlot(noteParameter(), ControlKind::Button), nullptr, 0, {});
    Parameter cutoff;
    cutoff.number = 74;
    SlotDialog knob(nullptr, {0, ControlKind::Knob, 0}, makeSlot(cutoff, ControlKind::Knob), nullptr, 0, {});
    for (wxDialog* dialog : std::initializer_list<wxDialog*>{&channels, &copy, &keyboard, &controllers, &options, &note, &knob})
        checkHelp(*dialog);
}

// Every list in a window, in the order they were made
static void findLists(wxWindow* window, std::vector<wxListCtrl*>& lists) {
    for (wxWindow* child : window->GetChildren()) {
        if (auto* list = dynamic_cast<wxListCtrl*>(child)) lists.push_back(list);
        findLists(child, lists);
    }
}

static void testMainWindow() {
    auto* frame = new MainFrame;
    frame->openInstrumentFile(wxString::FromUTF8(KMIDI_TEST_DATA "/lib/Test Poly.toml"));
    std::vector<wxListCtrl*> lists;
    findLists(frame, lists);
    CHECK(lists.size() == 2);
    if (lists.size() != 2) return;
    wxListCtrl* parameters = lists[0];
    wxListCtrl* controls = lists[1];

    // Selects a row of the parameters list and chooses Control, Place parameter
    auto place = [&](long row) {
        for (long r = 0; r < parameters->GetItemCount(); ++r) parameters->SetItemState(r, 0, wxLIST_STATE_SELECTED);
        parameters->SetItemState(row, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED,
                                 wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
        int id = frame->GetMenuBar()->FindMenuItem("Control", "Place parameter");
        CHECK(id != wxNOT_FOUND);
        wxCommandEvent event(wxEVT_MENU, id);
        frame->ProcessWindowEvent(event);
        return frame->GetStatusBar()->GetStatusText();
    };
    auto rowNamed = [&](const wxString& name) {
        for (long r = 0; r < parameters->GetItemCount(); ++r)
            if (parameters->GetItemText(r, 0) == name) return r;
        return -1L;
    };

    long drum = rowNamed("Bass Drum");
    CHECK(drum == parameters->GetItemCount() - 2);
    CHECK(parameters->GetItemText(drum, 1) == "Note C1 (36)" && parameters->GetItemText(drum, 2).empty());
    wxString said = place(drum);
    CHECK(said.StartsWith("Bass Drum is on Page 1, button "));
    CHECK(parameters->GetItemText(drum, 3).StartsWith("Page 1, button "));
    CHECK(parameters->GetItemText(rowNamed("Snare"), 3).empty());

    said = place(rowNamed("Bank Select"));
    CHECK(said.Contains("It sends bank number 1.") && said.EndsWith("The bank changes at the next program change."));

    bool found = false;
    for (long r = 0; r < controls->GetItemCount(); ++r)
        if (controls->GetItemText(r, 1) == "Bass Drum")
            found = controls->GetItemText(r, 2) == "Note C1 (36), velocity 100" &&
                    controls->GetItemText(r, 3).StartsWith("127 while held, 0 when released");
    CHECK(found);
    frame->Destroy();
}

int main(int argc, char** argv) {
    wxApp::SetInstance(new wxApp);
    wxInitializer initializer(argc, argv);
    if (!initializer.IsOk()) {
        std::printf("FAILED: wxWidgets couldn't start\n");
        return 1;
    }
    testControllersUnchanged();
    testNoteNames();
    testDialogHelp();
    testMainWindow();
    std::printf("%d checks, %d failures\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
