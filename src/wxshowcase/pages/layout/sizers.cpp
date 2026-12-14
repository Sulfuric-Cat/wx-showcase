#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/gbsizer.h>
#include <wx/log.h>

namespace {

using namespace wxshowcase;

// A coloured rectangle with a caption standing in for a real control.
wxWindow* Tile(wxWindow* parent, const wxString& text, int index = 0,
               const wxSize& size = wxDefaultSize)
{
    static const wxColour colours[] = {wxColour(174, 214, 241), wxColour(171, 235, 198),
                                       wxColour(249, 231, 159), wxColour(245, 183, 177),
                                       wxColour(215, 189, 226), wxColour(250, 215, 160)};
    auto* tile = new wxPanel(parent, wxID_ANY, wxDefaultPosition, size, wxBORDER_SIMPLE);
    tile->SetBackgroundColour(colours[static_cast<size_t>(index) % WXSIZEOF(colours)]);
    auto* label = new wxStaticText(tile, wxID_ANY, text);
    label->SetForegroundColour(wxColour(30, 30, 30));
    auto* sizer = new wxBoxSizer(wxVERTICAL);
    sizer->AddStretchSpacer();
    sizer->Add(label, wxSizerFlags().Centre().Border(wxALL, parent->FromDIP(6)));
    sizer->AddStretchSpacer();
    tile->SetSizer(sizer);
    return tile;
}

class SizersPage : public ui::DemoPage {
public:
    explicit SizersPage(wxWindow* parent);
};

SizersPage::SizersPage(wxWindow* parent) : DemoPage(parent)
{
    AddNote("Resize the window to see how each sizer distributes the available space.");

    // --- wxBoxSizer --------------------------------------------------------
    auto* box = AddSection("wxBoxSizer: proportions decide who gets the extra space",
                           wxHORIZONTAL);
    box->Add(Tile(Box(box), "proportion 0", 0), wxSizerFlags(0).Border());
    box->Add(Tile(Box(box), "proportion 1", 1), wxSizerFlags(1).Border());
    box->Add(Tile(Box(box), "proportion 2", 2), wxSizerFlags(2).Border());
    box->AddSpacer(FromDIP(30));
    box->Add(Tile(Box(box), "after a spacer", 3), wxSizerFlags(0).Border());

    auto* align = AddSection("wxSizerFlags: alignment and borders in the other direction",
                             wxHORIZONTAL);
    align->SetMinSize(wxSize(-1, FromDIP(110)));
    align->Add(Tile(Box(align), "Top()", 0), wxSizerFlags().Top().Border());
    align->Add(Tile(Box(align), "CentreVertical()", 1), wxSizerFlags().CentreVertical().Border());
    align->Add(Tile(Box(align), "Bottom()", 2), wxSizerFlags().Bottom().Border());
    align->Add(Tile(Box(align), "Expand()", 3), wxSizerFlags().Expand().Border());
    align->Add(Tile(Box(align), "TripleBorder()", 4), wxSizerFlags().Expand().TripleBorder());
    align->Add(Tile(Box(align), "Border(wxLEFT, 40)", 5),
               wxSizerFlags().Expand().Border(wxLEFT, FromDIP(40)));
    align->AddStretchSpacer();
    align->Add(Tile(Box(align), "after a stretch spacer", 0), wxSizerFlags().Expand().Border());

    // --- Grid sizers -------------------------------------------------------
    auto* grids = new wxBoxSizer(wxHORIZONTAL);
    Root()->Add(grids, wxSizerFlags().Expand());

    auto* gridBox = new wxStaticBoxSizer(wxVERTICAL, this, "wxGridSizer: equal cells");
    auto* grid = new wxGridSizer(3, FromDIP(wxSize(4, 4)));
    for (int i = 0; i < 6; ++i) {
        grid->Add(Tile(gridBox->GetStaticBox(), i == 4 ? "a wider one" : wxString::Format("%d", i),
                       i),
                  wxSizerFlags().Expand());
    }
    gridBox->Add(grid, ui::Fill(1));
    grids->Add(gridBox, ui::Fill(1));

    auto* flexBox = new wxStaticBoxSizer(wxVERTICAL, this,
                                         "wxFlexGridSizer: columns as wide as needed");
    auto* flex = new wxFlexGridSizer(3, FromDIP(wxSize(4, 4)));
    flex->AddGrowableCol(1, 1);  // only the middle column grows
    flex->AddGrowableRow(1, 1);
    const char* const flexLabels[] = {"0", "growable column", "2", "growable row", "4", "5"};
    for (int i = 0; i < 6; ++i)
        flex->Add(Tile(flexBox->GetStaticBox(), flexLabels[i], i), wxSizerFlags().Expand());
    flexBox->Add(flex, ui::Fill(1));
    grids->Add(flexBox, ui::Fill(1));

    auto* bagBox = new wxStaticBoxSizer(wxVERTICAL, this, "wxGridBagSizer: explicit cells, spans");
    auto* bag = new wxGridBagSizer(FromDIP(4), FromDIP(4));
    wxWindow* bagParent = bagBox->GetStaticBox();
    bag->Add(Tile(bagParent, "(0,0) spans 2 columns", 0), wxGBPosition(0, 0), wxGBSpan(1, 2),
             wxEXPAND);
    bag->Add(Tile(bagParent, "(0,2) spans 3 rows", 1), wxGBPosition(0, 2), wxGBSpan(3, 1),
             wxEXPAND);
    bag->Add(Tile(bagParent, "(1,0)", 2), wxGBPosition(1, 0), wxDefaultSpan, wxEXPAND);
    bag->Add(Tile(bagParent, "(1,1)", 3), wxGBPosition(1, 1), wxDefaultSpan, wxEXPAND);
    bag->Add(Tile(bagParent, "(2,0) spans 2 columns", 4), wxGBPosition(2, 0), wxGBSpan(1, 2),
             wxEXPAND);
    bag->AddGrowableCol(1);
    bag->AddGrowableRow(1);
    bagBox->Add(bag, ui::Fill(1));
    grids->Add(bagBox, ui::Fill(1));

    // --- wxWrapSizer -------------------------------------------------------
    auto* wrapBox = AddSection("wxWrapSizer: starts a new row when the current one is full");
    auto* wrap = new wxWrapSizer(wxHORIZONTAL, wxREMOVE_LEADING_SPACES);
    for (int i = 0; i < 14; ++i) {
        wrap->Add(Tile(Box(wrapBox), wxString::Format("item %d", i + 1), i,
                       FromDIP(wxSize(70 + (i * 37) % 60, -1))),
                  wxSizerFlags().Border(wxALL, FromDIP(3)));
    }
    wrapBox->Add(wrap, ui::Fill());

    // --- Dialog buttons ----------------------------------------------------
    auto* buttonsBox = AddSection("wxStdDialogButtonSizer: buttons in the order of the platform");
    auto* buttons = new wxStdDialogButtonSizer;
    for (const int id : {wxID_OK, wxID_CANCEL, wxID_APPLY, wxID_HELP})
        buttons->AddButton(new wxButton(Box(buttonsBox), id));
    buttons->Realize();
    buttonsBox->Add(buttons, ui::Fill());

    // --- Dynamic changes ---------------------------------------------------
    auto* dynamic = AddSection("Changing a layout at run time", wxHORIZONTAL);
    auto* hide = new wxCheckBox(Box(dynamic), wxID_ANY, "Hide the wxWrapSizer section");
    hide->Bind(wxEVT_CHECKBOX, [this, wrapBox](wxCommandEvent& event) {
        // wxSizer::Show() hides or shows everything inside a nested sizer.
        Root()->Show(wrapBox, !event.IsChecked(), true);
        FitInside();
    });
    auto* rtl = new wxCheckBox(Box(dynamic), wxID_ANY, "Right-to-left layout for this page");
    rtl->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& event) {
        // Sizers mirror themselves for right-to-left languages.
        SetLayoutDirection(event.IsChecked() ? wxLayout_RightToLeft : wxLayout_LeftToRight);
        FitInside();
        Refresh();
        wxLogMessage("Layout direction is now %s",
                     event.IsChecked() ? "right-to-left" : "left-to-right");
    });
    dynamic->Add(hide, ui::Cell());
    dynamic->Add(rtl, ui::Cell());
}

WXSHOWCASE_PAGE(SizersPage, core::category::kLayout, 10, "Sizers",
                "How the sizer classes lay out a window: boxes with proportions, three kinds "
                "of grids, wrapping rows and platform-ordered dialog buttons.",
                "wxBoxSizer", "wxSizerFlags", "wxGridSizer", "wxFlexGridSizer", "wxGridBagSizer",
                "wxWrapSizer", "wxStaticBoxSizer", "wxStdDialogButtonSizer");

}  // namespace
