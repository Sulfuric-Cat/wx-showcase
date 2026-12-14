#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/artprov.h>
#include <wx/checkbox.h>
#include <wx/log.h>
#include <wx/popupwin.h>
#include <wx/richtooltip.h>
#include <wx/slider.h>
#include <wx/tipwin.h>
#include <wx/tooltip.h>

namespace {

using namespace wxshowcase;

// A popup with controls in it, closed by clicking anywhere else.
class VolumePopup : public wxPopupTransientWindow {
public:
    explicit VolumePopup(wxWindow* parent)
        : wxPopupTransientWindow(parent, wxBORDER_SIMPLE | wxPU_CONTAINS_CONTROLS)
    {
        auto* panel = new wxPanel(this);
        auto* sizer = new wxBoxSizer(wxVERTICAL);
        sizer->Add(new wxStaticText(panel, wxID_ANY, "Volume"), wxSizerFlags().Border());
        auto* slider = new wxSlider(panel, wxID_ANY, 60, 0, 100, wxDefaultPosition,
                                    FromDIP(wxSize(200, -1)), wxSL_HORIZONTAL | wxSL_VALUE_LABEL);
        sizer->Add(slider, wxSizerFlags().Border(wxLEFT | wxRIGHT));
        sizer->Add(new wxCheckBox(panel, wxID_ANY, "Mute"), wxSizerFlags().Border());
        panel->SetSizerAndFit(sizer);
        SetClientSize(panel->GetSize());
        slider->Bind(wxEVT_SLIDER, [](wxCommandEvent& event) {
            wxLogMessage("Volume: %d", event.GetInt());
        });
    }

protected:
    // Called when the popup is closed because of a click outside it.
    void OnDismiss() override { wxLogMessage("wxPopupTransientWindow dismissed"); }
};

class PopupsPage : public ui::DemoPage {
public:
    explicit PopupsPage(wxWindow* parent);
};

PopupsPage::PopupsPage(wxWindow* parent) : DemoPage(parent)
{
    // --- Plain tooltips ----------------------------------------------------
    auto* tips = AddSection("wxToolTip: hover over the buttons", wxHORIZONTAL);
    auto* simple = new wxButton(Box(tips), wxID_ANY, "A simple tooltip");
    simple->SetToolTip("Set with wxWindow::SetToolTip()");
    auto* multiline = new wxButton(Box(tips), wxID_ANY, "A long tooltip");
    multiline->SetToolTip("Tooltips can have several lines:\n- separated by line breaks,\n- or "
                          "wrapped automatically when they are very long, as this last line is "
                          "meant to show.");
    auto* enable = new wxCheckBox(Box(tips), wxID_ANY, "Tooltips enabled in the whole program");
    enable->SetValue(true);
    enable->Bind(wxEVT_CHECKBOX,
                 [](wxCommandEvent& event) { wxToolTip::Enable(event.IsChecked()); });
    tips->Add(simple, ui::Cell());
    tips->Add(multiline, ui::Cell());
    tips->Add(enable, ui::Cell());
    tips->Add(ui::ActionButton(Box(tips), "Show after 0.1 s instead of the default", [] {
                  wxToolTip::SetDelay(100);
                  wxToolTip::SetAutoPop(10000);
                  wxLogMessage("wxToolTip::SetDelay(100) and SetAutoPop(10000) called");
              }),
              ui::Cell());

    // --- Rich tooltips -----------------------------------------------------
    auto* rich = AddSection("wxRichToolTip: a balloon with a title and an icon", wxHORIZONTAL);
    const auto addRich = [&](const wxString& label, std::function<void(wxRichToolTip&)> setup) {
        auto* button = new wxButton(Box(rich), wxID_ANY, label);
        button->Bind(wxEVT_BUTTON, [button, setup](wxCommandEvent&) {
            // The object only describes the tip; the tip destroys itself.
            wxRichToolTip tip("Rich tooltip", "Shown by the program at a moment of its "
                                              "choosing,\nfor example to explain why an input "
                                              "is not valid.");
            setup(tip);
            tip.ShowFor(button);
        });
        rich->Add(button, ui::Cell());
    };
    addRich("Information", [](wxRichToolTip& tip) { tip.SetIcon(wxICON_INFORMATION); });
    addRich("Warning, coloured", [](wxRichToolTip& tip) {
        tip.SetIcon(wxICON_WARNING);
        tip.SetBackgroundColour(wxColour(255, 243, 205), wxColour(255, 224, 130));
    });
    addRich("Tip pointing from below", [](wxRichToolTip& tip) {
        tip.SetIcon(wxArtProvider::GetBitmapBundle(wxART_TIP, wxART_OTHER, wxSize(32, 32)));
        tip.SetTipKind(wxTipKind_Bottom);
        tip.SetTimeout(6000);
    });

    // --- Tip and popup windows ---------------------------------------------
    auto* windows = AddSection("wxTipWindow and wxPopupTransientWindow", wxHORIZONTAL);
    auto* tipButton = new wxButton(Box(windows), wxID_ANY, "wxTipWindow");
    tipButton->Bind(wxEVT_BUTTON, [tipButton](wxCommandEvent&) {
        // Disappears on the next click or key press.
        wxTipWindow::New(tipButton, "A tip window shows a text, wrapped to the given width, "
                                    "until the user clicks or presses a key.",
                         tipButton->FromDIP(220));
    });
    auto* popupButton = new wxButton(Box(windows), wxID_ANY, "Popup with controls");
    popupButton->Bind(wxEVT_BUTTON, [popupButton](wxCommandEvent&) {
        auto* popup = new VolumePopup(popupButton);
        // Position() places the popup next to a rectangle, on whichever
        // side has enough room on the screen.
        popup->Position(popupButton->GetScreenPosition(), popupButton->GetSize());
        popup->Popup();
    });
    windows->Add(tipButton, ui::Cell());
    windows->Add(popupButton, ui::Cell());
}

WXSHOWCASE_PAGE(PopupsPage, core::category::kDesktop, 20, "Tooltips and popups",
                "Plain and rich tooltips, the tip window, and a transient popup window "
                "containing controls.",
                "wxToolTip", "wxRichToolTip", "wxTipWindow", "wxPopupTransientWindow",
                "wxPopupWindow");

}  // namespace
