// Dialogs for the Layout menu: copying pages for another MIDI channel, the keyboard's zones, and the wheels, touch
// strip and pedals.
#pragma once

#include <map>
#include <vector>

#include <wx/dialog.h>

#include "Kmt.h"
#include "Layout.h"

class wxButton;
class wxCheckBox;
class wxChoice;
class wxSpinCtrl;
class wxStaticText;
class wxTextCtrl;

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

// Moves each MIDI channel the template sends on to another: one choice for each channel in use, labelled with what
// sends on it, so an instrument's parts can be set to the channels it listens on in one step
class ChannelsDialog : public wxDialog {
public:
    ChannelsDialog(wxWindow* parent, const kmidi::Layout& layout);
    // Each channel in use (0-15) and the channel it moves to; only the ones that change
    std::map<int, int> changes() const;

private:
    bool TransferDataFromWindow() override;
    std::vector<int> from_;
    std::vector<wxChoice*> to_;
};

// Sets the keyboard's zones: each zone's keys, channel, transposition, colour, velocity curve and priority, and
// whether it is turned off. One zone is shown at a time, chosen from a list; zones can be split and joined.
class KeyboardDialog : public wxDialog {
public:
    KeyboardDialog(wxWindow* parent, const kmidi::Layout& layout);
    // Applies the zones to a layout
    void apply(kmidi::Layout& layout) const { layout.zones = layout_.zones; }

private:
    void load(int index);
    bool save(int index);  // false, with a message, if the zone's highest key isn't possible
    void refreshZones(int select);
    wxString itemText(int index) const;
    void onSplit();
    void onJoin();
    bool TransferDataFromWindow() override;

    kmidi::Layout layout_;  // a copy, for its zones and channel
    int shown_ = 0;
    std::vector<std::string> colourNames_;   // the colour each item of colour_ after the first stands for
    std::vector<std::string> curveNames_;    // the velocity curve each item of curve_ stands for
    std::vector<std::string> priorityNames_; // the priority each item of priority_ stands for
    wxChoice* zone_ = nullptr;
    wxChoice* highestKey_ = nullptr;
    wxChoice* channel_ = nullptr;
    wxSpinCtrl* transpose_ = nullptr;
    wxChoice* colour_ = nullptr;
    wxChoice* curve_ = nullptr;
    wxChoice* priority_ = nullptr;
    wxCheckBox* off_ = nullptr;
    wxButton* split_ = nullptr;
    wxButton* join_ = nullptr;
};

// Sets the template's picture, whether its name is hidden over the picture, and the MIDI port it sends from
class TemplateOptionsDialog : public wxDialog {
public:
    TemplateOptionsDialog(wxWindow* parent, const kmidi::TemplateOptions& options);
    kmidi::TemplateOptions options() const;

private:
    void showPicture();
    void onChoose();
    kmidi::TemplateOptions options_;
    wxTextCtrl* picture_ = nullptr;
    wxButton* remove_ = nullptr;
    wxCheckBox* hideName_ = nullptr;
    wxChoice* midiOutput_ = nullptr;
    std::vector<std::string> outputNames_;  // the setting each item of midiOutput_ stands for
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
