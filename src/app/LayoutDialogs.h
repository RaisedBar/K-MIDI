// Dialogs for the Layout menu: copying pages for another MIDI channel, and the keyboard's zones.
#pragma once

#include <wx/dialog.h>

#include "Layout.h"

class wxChoice;
class wxSpinCtrl;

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
