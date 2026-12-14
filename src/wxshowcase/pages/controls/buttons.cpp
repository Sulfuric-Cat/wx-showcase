#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/artprov.h>
#include <wx/bmpbuttn.h>
#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/commandlinkbutton.h>
#include <wx/log.h>
#include <wx/radiobox.h>
#include <wx/radiobut.h>
#include <wx/tglbtn.h>

namespace {

using namespace wxshowcase;

class ButtonsPage : public ui::DemoPage {
public:
    explicit ButtonsPage(wxWindow* parent);
};

ButtonsPage::ButtonsPage(wxWindow* parent) : DemoPage(parent)
{
    const auto art = [](const wxArtID& id) {
        return wxArtProvider::GetBitmapBundle(id, wxART_BUTTON);
    };

    // --- wxButton ----------------------------------------------------------
    auto* push = AddSection("wxButton", wxVERTICAL);
    auto* row1 = new wxWrapSizer(wxHORIZONTAL, wxREMOVE_LEADING_SPACES);
    auto* row2 = new wxWrapSizer(wxHORIZONTAL, wxREMOVE_LEADING_SPACES);
    push->Add(row1, wxSizerFlags().Expand());
    push->Add(row2, wxSizerFlags().Expand());

    row1->Add(new wxButton(Box(push), wxID_ANY, "&Plain"), ui::Cell());
    // A stock ID provides the label (and, on some platforms, an icon).
    row1->Add(new wxButton(Box(push), wxID_SAVE), ui::Cell());
    row1->Add(new wxButton(Box(push), wxID_ANY, "Exact fit", wxDefaultPosition, wxDefaultSize,
                           wxBU_EXACTFIT),
              ui::Cell());
    auto* disabled = new wxButton(Box(push), wxID_ANY, "Disabled");
    disabled->Disable();
    row1->Add(disabled, ui::Cell());
    auto* markup = new wxButton(Box(push), wxID_ANY, wxString());
    markup->SetLabelMarkup("<b>Bold</b> and <span foreground='red'>red</span>");
    row1->Add(markup, ui::Cell());
    auto* shield = new wxButton(Box(push), wxID_ANY, "Needs elevation");
    shield->SetAuthNeeded();  // shows the UAC shield under Windows
    row1->Add(shield, ui::Cell());

    auto* left = new wxButton(Box(push), wxID_ANY, "Bitmap on the left");
    left->SetBitmap(art(wxART_INFORMATION));
    row2->Add(left, ui::Cell());
    auto* right = new wxButton(Box(push), wxID_ANY, "Bitmap on the right");
    right->SetBitmap(art(wxART_GO_FORWARD), wxRIGHT);
    row2->Add(right, ui::Cell());
    auto* top = new wxButton(Box(push), wxID_ANY, "Bitmap on top");
    top->SetBitmap(art(wxART_GO_UP), wxTOP);
    top->SetBitmapMargins(FromDIP(4), FromDIP(4));
    row2->Add(top, ui::Cell());
    row2->Add(new wxBitmapButton(Box(push), wxID_ANY, art(wxART_FILE_OPEN)), ui::Cell());
    row2->Add(wxBitmapButton::NewCloseButton(Box(push), wxID_ANY), ui::Cell());

    // --- Toggle buttons ----------------------------------------------------
    auto* toggles = AddSection("wxToggleButton and wxBitmapToggleButton", wxHORIZONTAL);
    toggles->Add(new wxToggleButton(Box(toggles), wxID_ANY, "&Toggle me"), ui::Cell());
    auto* pressed = new wxToggleButton(Box(toggles), wxID_ANY, "Initially pressed");
    pressed->SetValue(true);
    toggles->Add(pressed, ui::Cell());
    toggles->Add(new wxBitmapToggleButton(Box(toggles), wxID_ANY, art(wxART_TIP)), ui::Cell());

    // --- Command link ------------------------------------------------------
    auto* links = AddSection("wxCommandLinkButton", wxHORIZONTAL);
    links->Add(new wxCommandLinkButton(Box(links), wxID_ANY, "Do the recommended thing",
                                       "The note below the main label explains the choice."),
               ui::Cell());
    links->Add(new wxCommandLinkButton(Box(links), wxID_ANY, "Do something else",
                                       "Native under Windows, generic elsewhere."),
               ui::Cell());

    // --- Check boxes -------------------------------------------------------
    auto* checks = AddSection("wxCheckBox", wxHORIZONTAL);
    auto* normal = new wxCheckBox(Box(checks), wxID_ANY, "&Normal");
    normal->SetValue(true);
    checks->Add(normal, ui::Cell());
    auto* tri = new wxCheckBox(Box(checks), wxID_ANY, "&Three states", wxDefaultPosition,
                               wxDefaultSize, wxCHK_3STATE | wxCHK_ALLOW_3RD_STATE_FOR_USER);
    tri->Set3StateValue(wxCHK_UNDETERMINED);
    checks->Add(tri, ui::Cell());
    checks->Add(new wxCheckBox(Box(checks), wxID_ANY, "Label on the left", wxDefaultPosition,
                               wxDefaultSize, wxALIGN_RIGHT),
                ui::Cell());

    // --- Radio buttons -----------------------------------------------------
    auto* radios = AddSection("wxRadioButton and wxRadioBox", wxHORIZONTAL);
    auto* group = new wxBoxSizer(wxVERTICAL);
    // wxRB_GROUP starts a new group; the following buttons belong to it.
    group->Add(new wxRadioButton(Box(radios), wxID_ANY, "Small", wxDefaultPosition, wxDefaultSize,
                                 wxRB_GROUP),
               wxSizerFlags().Border(wxBOTTOM, FromDIP(4)));
    group->Add(new wxRadioButton(Box(radios), wxID_ANY, "Medium"),
               wxSizerFlags().Border(wxBOTTOM, FromDIP(4)));
    group->Add(new wxRadioButton(Box(radios), wxID_ANY, "Large"));
    radios->Add(group, ui::Cell());

    const wxString flavours[] = {"Vanilla", "Chocolate", "Strawberry", "Pistachio", "Lemon",
                                 "Coffee"};
    auto* box = new wxRadioBox(Box(radios), wxID_ANY, "wxRadioBox in 3 columns",
                               wxDefaultPosition, wxDefaultSize, WXSIZEOF(flavours), flavours, 3,
                               wxRA_SPECIFY_COLS);
    box->SetItemToolTip(1, "Each item can have its own tooltip");
    box->Enable(4, false);
    radios->Add(box, ui::Cell());

    // Command events propagate to the parent, so one handler on the page per
    // event type is enough for all the controls above.
    Bind(wxEVT_BUTTON, [](wxCommandEvent& event) {
        const auto* button = wxDynamicCast(event.GetEventObject(), wxAnyButton);
        wxLogMessage("wxEVT_BUTTON from \"%s\"", button ? button->GetLabelText() : wxString());
    });
    Bind(wxEVT_TOGGLEBUTTON, [](wxCommandEvent& event) {
        wxLogMessage("wxEVT_TOGGLEBUTTON: now %s", event.IsChecked() ? "pressed" : "released");
    });
    Bind(wxEVT_CHECKBOX, [](wxCommandEvent& event) {
        const auto* box = wxStaticCast(event.GetEventObject(), wxCheckBox);
        static const char* const states[] = {"unchecked", "checked", "undetermined"};
        wxLogMessage("wxEVT_CHECKBOX from \"%s\": %s", box->GetLabelText(),
                     states[box->Get3StateValue()]);
    });
    Bind(wxEVT_RADIOBUTTON, [](wxCommandEvent& event) {
        wxLogMessage("wxEVT_RADIOBUTTON: \"%s\" selected",
                     wxStaticCast(event.GetEventObject(), wxRadioButton)->GetLabelText());
    });
    Bind(wxEVT_RADIOBOX, [](wxCommandEvent& event) {
        wxLogMessage("wxEVT_RADIOBOX: item %d, \"%s\"", event.GetSelection(), event.GetString());
    });
}

WXSHOWCASE_PAGE(ButtonsPage, core::category::kControls, 10, "Buttons",
                "Push buttons with stock labels, markup and bitmaps, toggle and command link "
                "buttons, check boxes and radio buttons.",
                "wxButton", "wxBitmapButton", "wxToggleButton", "wxBitmapToggleButton",
                "wxCommandLinkButton", "wxCheckBox", "wxRadioButton", "wxRadioBox");

}  // namespace
