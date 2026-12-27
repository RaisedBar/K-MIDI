// Windows implementation of a11y::setName() using MSAA dynamic annotation (IAccPropServices).
// Kept apart from Announce_msw.cpp: <initguid.h> here defines the PROPID_ACC_* GUIDs, and including
// <uiautomation.h> in the same file would define the UIA GUIDs a second time.
#include "Announce.h"

#include <wx/spinctrl.h>

#include <windows.h>
#include <initguid.h>
#include <oleacc.h>
#include <commctrl.h>

namespace a11y {

void setName(wxWindow* window, const wxString& name) {
    if (!window) return;
    static IAccPropServices* services = [] {
        IAccPropServices* p = nullptr;
        if (FAILED(CoCreateInstance(__uuidof(CAccPropServices), nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&p))))
            p = nullptr;
        return p;
    }();
    if (!services) return;
    HWND hwnd = static_cast<HWND>(window->GetHWND());
    services->SetHwndPropStr(hwnd, static_cast<DWORD>(OBJID_CLIENT), CHILDID_SELF, PROPID_ACC_NAME, name.wc_str());
    // A number field's window is its arrows; the text field that gets the focus is a separate one beside it
    if (window->IsKindOf(wxCLASSINFO(wxSpinCtrl)))
        if (HWND field = reinterpret_cast<HWND>(SendMessage(hwnd, UDM_GETBUDDY, 0, 0)))
            services->SetHwndPropStr(field, static_cast<DWORD>(OBJID_CLIENT), CHILDID_SELF, PROPID_ACC_NAME,
                                     name.wc_str());
}

}  // namespace a11y
