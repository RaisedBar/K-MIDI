// Dialogs for the Layout menu: copying pages for another MIDI channel, the keyboard's zones, and the wheels, touch
// strip and pedals.
#pragma once

#include <wx/dialog.h>

#include "Kmt.h"
#include "Layout.h"

class wxCheckBox;
class wxChoice;
class wxSpinCtrl;
class wxStaticText;

// Chooses pages to copy, and the channel the copies send on (for an instrument with two or more parts)
class CopyPagesDialog : public wxDialog {
public:
    // pageCount is the number of pages; templateChannel is 0-15
    CopyPagesDialog(wxWindow* parent, int pageCount, int templateChannel);
    int firstPage() const;  // from 0
    int lastPage() const;
    int channel() const;  // 0-15

private:
    bool TransferDataFromWindow() override;
    wxSpinCtrl* first_ = nullptr;
    wxSpinCtrl* last_ = nullptr;
    wxChoice* channel_ = nullptr;
};

// Sets the keyboard to one zone, or splits it into two zones on different channels
class KeyboardDialog : public wxDialog {
public:
    KeyboardDialog(wxWindow* parent, const kmidi::Layout& layout);
    // Applies the choices to a layout's zones
    void apply(kmidi::Layout& layout) const;

private:
    void updateEnabled();
    wxChoice* mode_ = nullptr;
    wxChoice* wholeChannel_ = nullptr;
    wxChoice* splitKey_ = nullptr;
    wxChoice* lowerChannel_ = nullptr;
    wxChoice* upperChannel_ = nullptr;
};

// Sets what the wheels, touch strip and pedals send. One controller is shown at a time, chosen from a list.
class ControllersDialog : public wxDialog {
public:
    ControllersDialog(wxWindow* parent, const kmidi::Controllers& controllers, int templateChannel);
    kmidi::Controllers controllers() const { return controllers_; }

private:
    void load(int index);  // shows the controller's settings
    void save(int index);  // takes the controller's settings from the fields
    void updateEnabled();
    wxString itemText(int index) const;
    bool TransferDataFromWindow() override;
    // The controller at the index of controller_: a wheel or the touch strip, or a pedal
    kmidi::ControllerMapping* mappingAt(int index);
    kmidi::PedalSettings* pedalAt(int index);

    kmidi::Controllers controllers_;
    int templateChannel_ = 0;
    int shown_ = 0;
    wxChoice* controller_ = nullptr;
    wxChoice* pedalMode_ = nullptr;
    wxChoice* sends_ = nullptr;
    wxStaticText* ccLabel_ = nullptr;
    wxSpinCtrl* cc_ = nullptr;
    wxStaticText* channelLabel_ = nullptr;
    wxChoice* channel_ = nullptr;
    wxSpinCtrl* ringCc_ = nullptr;
    wxChoice* ringChannel_ = nullptr;
    wxSpinCtrl* minimum_ = nullptr;
    wxSpinCtrl* maximum_ = nullptr;
    wxCheckBox* invert_ = nullptr;
    wxCheckBox* swap_ = nullptr;
};
