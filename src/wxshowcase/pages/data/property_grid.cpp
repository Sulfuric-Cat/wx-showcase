#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/artprov.h>
#include <wx/button.h>
#include <wx/datectrl.h>
#include <wx/log.h>
#include <wx/propgrid/advprops.h>
#include <wx/propgrid/manager.h>
#include <wx/propgrid/propgrid.h>
#include <wx/settings.h>

namespace {

using namespace wxshowcase;

class PropertyGridPage : public wxPanel {
public:
    explicit PropertyGridPage(wxWindow* parent);

private:
    void FillBasicPage(wxPropertyGridPage* page);
    void FillAdvancedPage(wxPropertyGridPage* page);
    void DumpValues();

    wxPropertyGridManager* m_manager = nullptr;
    wxTextCtrl* m_output = nullptr;
};

PropertyGridPage::PropertyGridPage(wxWindow* parent) : wxPanel(parent)
{
    // wxPropertyGridManager adds a toolbar, pages and a description box to
    // the plain wxPropertyGrid.
    m_manager = new wxPropertyGridManager(this, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                          wxPG_BOLD_MODIFIED | wxPG_SPLITTER_AUTO_CENTER |
                                              wxPG_TOOLBAR | wxPG_DESCRIPTION |
                                              wxPGMAN_DEFAULT_STYLE);
    m_manager->SetExtraStyle(wxPG_EX_MODE_BUTTONS | wxPG_EX_HELP_AS_TOOLTIPS);
    m_manager->SetDescBoxHeight(FromDIP(70));

    FillBasicPage(m_manager->AddPage(
        "Basic types", wxArtProvider::GetBitmapBundle(wxART_LIST_VIEW, wxART_TOOLBAR)));
    FillAdvancedPage(m_manager->AddPage(
        "Editors with dialogs", wxArtProvider::GetBitmapBundle(wxART_REPORT_VIEW, wxART_TOOLBAR)));
    m_manager->SelectPage(0);

    auto* side = new wxBoxSizer(wxVERTICAL);
    auto* dump = new wxButton(this, wxID_ANY, "Show all values");
    auto* collapse = new wxButton(this, wxID_ANY, "Collapse all");
    auto* expand = new wxButton(this, wxID_ANY, "Expand all");
    m_output = ui::NewOutput(this, 10);
    auto* buttons = new wxBoxSizer(wxHORIZONTAL);
    buttons->Add(dump, wxSizerFlags().Border(wxRIGHT));
    buttons->Add(collapse, wxSizerFlags().Border(wxRIGHT));
    buttons->Add(expand);
    side->Add(buttons, wxSizerFlags().Border(wxBOTTOM));
    side->Add(m_output, wxSizerFlags(1).Expand());

    dump->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { DumpValues(); });
    collapse->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { m_manager->CollapseAll(); });
    expand->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { m_manager->ExpandAll(); });

    m_manager->Bind(wxEVT_PG_CHANGING, [](wxPropertyGridEvent& event) {
        // A change can be refused before it happens.
        if (event.GetPropertyName() == "Name" && event.GetValue().GetString().empty()) {
            event.Veto();
            event.SetValidationFailureMessage("The name cannot be empty.");
        }
    });
    m_manager->Bind(wxEVT_PG_CHANGED, [](wxPropertyGridEvent& event) {
        wxLogMessage("wxEVT_PG_CHANGED: %s = %s", event.GetPropertyName(),
                     event.GetProperty()->GetValueAsString());
    });

    auto* sizer = new wxBoxSizer(wxHORIZONTAL);
    sizer->Add(m_manager, ui::Fill(3));
    sizer->Add(side, ui::Fill(2));
    SetSizer(sizer);
    DumpValues();
}

void PropertyGridPage::FillBasicPage(wxPropertyGridPage* page)
{
    page->Append(new wxPropertyCategory("Text"));
    wxPGProperty* name = page->Append(new wxStringProperty("Name", wxPG_LABEL, "Main window"));
    name->SetHelpString("A plain string. Emptying it is refused by the wxEVT_PG_CHANGING "
                        "handler of this page.");
    wxPGProperty* hint = page->Append(new wxStringProperty("Comment", wxPG_LABEL));
    hint->SetAttribute(wxPG_ATTR_HINT, "Shown while the value is empty");
    page->Append(new wxLongStringProperty("Description", wxPG_LABEL,
                                          "A longer text that is\nedited in a dialog."));

    page->Append(new wxPropertyCategory("Numbers"));
    wxPGProperty* width = page->Append(new wxIntProperty("Width", wxPG_LABEL, 640));
    width->SetAttribute(wxPG_ATTR_MIN, 100);
    width->SetAttribute(wxPG_ATTR_MAX, 4000);
    width->SetAttribute(wxPG_ATTR_UNITS, "px");
    width->SetEditor(wxPGEditor_SpinCtrl);
    width->SetAttribute(wxPG_ATTR_SPINCTRL_STEP, 10);
    width->SetHelpString("An integer between 100 and 4000 edited with a spin control.");
    page->Append(new wxUIntProperty("Colour depth", wxPG_LABEL, 24));
    wxPGProperty* opacity = page->Append(new wxFloatProperty("Opacity", wxPG_LABEL, 0.85));
    opacity->SetAttribute(wxPG_FLOAT_PRECISION, 2);
    opacity->SetAttribute(wxPG_ATTR_MIN, 0.0);
    opacity->SetAttribute(wxPG_ATTR_MAX, 1.0);

    page->Append(new wxPropertyCategory("Choices"));
    wxPGProperty* visible = page->Append(new wxBoolProperty("Visible", wxPG_LABEL, true));
    visible->SetAttribute(wxPG_BOOL_USE_CHECKBOX, true);
    page->Append(new wxBoolProperty("Resizable (as a choice)", "Resizable", true));

    wxPGChoices alignments;
    alignments.Add("Left", wxALIGN_LEFT);
    alignments.Add("Centre", wxALIGN_CENTRE_HORIZONTAL);
    alignments.Add("Right", wxALIGN_RIGHT);
    page->Append(new wxEnumProperty("Alignment", wxPG_LABEL, alignments, wxALIGN_LEFT));

    wxArrayString units;
    for (const char* unit : {"px", "pt", "em", "%"})
        units.push_back(unit);
    page->Append(new wxEditEnumProperty("Unit (editable)", "Unit", units, wxArrayInt(), "px"));

    wxPGChoices styles;
    styles.Add("Caption", wxCAPTION);
    styles.Add("Close box", wxCLOSE_BOX);
    styles.Add("Maximize box", wxMAXIMIZE_BOX);
    styles.Add("Minimize box", wxMINIMIZE_BOX);
    styles.Add("Resize border", wxRESIZE_BORDER);
    wxPGProperty* flags = page->Append(new wxFlagsProperty(
        "Window style", wxPG_LABEL, styles, wxCAPTION | wxCLOSE_BOX | wxRESIZE_BORDER));
    flags->SetHelpString("A set of flags: each bit is a boolean sub-property.");
    page->Collapse(flags);

    // Properties can be nested: the parent shows the values of its children.
    page->Append(new wxPropertyCategory("Composed"));
    wxPGProperty* position = page->Append(new wxStringProperty("Position", wxPG_LABEL, "<composed>"));
    page->AppendIn(position, new wxIntProperty("X", wxPG_LABEL, 120));
    page->AppendIn(position, new wxIntProperty("Y", wxPG_LABEL, 80));
    wxPGProperty* readOnly = page->Append(new wxStringProperty("Identifier", wxPG_LABEL, "wxID_ANY"));
    readOnly->ChangeFlag(wxPGFlags::ReadOnly, true);
    wxPGProperty* disabled = page->Append(new wxIntProperty("Disabled", wxPG_LABEL, 42));
    disabled->Enable(false);
}

void PropertyGridPage::FillAdvancedPage(wxPropertyGridPage* page)
{
    page->Append(new wxPropertyCategory("Appearance"));
    wxPGProperty* colour =
        page->Append(new wxColourProperty("Colour", wxPG_LABEL, wxColour(41, 128, 185)));
    colour->SetAttribute(wxPG_COLOUR_HAS_ALPHA, true);
    page->Append(new wxSystemColourProperty("System colour", wxPG_LABEL,
                                            wxSYS_COLOUR_HIGHLIGHT));
    wxPGProperty* font = page->Append(new wxFontProperty("Font", wxPG_LABEL, GetFont()));
    page->Collapse(font);
    page->Append(new wxCursorProperty("Cursor", wxPG_LABEL, wxCURSOR_HAND));

    page->Append(new wxPropertyCategory("Files"));
    wxPGProperty* file = page->Append(new wxFileProperty("File", wxPG_LABEL));
    file->SetAttribute(wxPG_FILE_WILDCARD, "Text files (*.txt)|*.txt|All files (*.*)|*.*");
    file->SetAttribute(wxPG_DIALOG_TITLE, "Choose a text file");
    page->Append(new wxDirProperty("Directory", wxPG_LABEL));
    page->Append(new wxImageFileProperty("Image", wxPG_LABEL));

    page->Append(new wxPropertyCategory("Lists and dates"));
    wxArrayString paths;
    paths.push_back("include");
    paths.push_back("src");
    page->Append(new wxArrayStringProperty("Search paths", wxPG_LABEL, paths));

    wxPGChoices toppings;
    for (const char* topping : {"Cheese", "Mushrooms", "Olives", "Peppers", "Onions"})
        toppings.Add(topping);
    wxArrayString chosen;
    chosen.push_back("Cheese");
    chosen.push_back("Olives");
    page->Append(new wxMultiChoiceProperty("Toppings", wxPG_LABEL, toppings, chosen));

    wxPGProperty* date = page->Append(new wxDateProperty("Date", wxPG_LABEL, wxDateTime::Today()));
    date->SetAttribute(wxPG_DATE_PICKER_STYLE, static_cast<long>(wxDP_DROPDOWN | wxDP_SHOWCENTURY));
}

void PropertyGridPage::DumpValues()
{
    wxString text;
    // An iterator visits all the properties of the current page.
    wxPropertyGridPage* page = m_manager->GetCurrentPage();
    for (wxPropertyGridIterator it = page->GetIterator(wxPG_ITERATE_DEFAULT); !it.AtEnd(); ++it) {
        const wxPGProperty* property = *it;
        text += wxString(' ', 2 * property->GetDepth() - 2);
        if (property->IsCategory())
            text += wxString::Format("[%s]\n", property->GetLabel());
        else
            text += wxString::Format("%s = %s\n", property->GetName(),
                                     property->GetValueAsString());
    }
    m_output->ChangeValue(text);
}

WXSHOWCASE_PAGE(PropertyGridPage, core::category::kData, 50, "wxPropertyGrid",
                "The two-column property editor with its manager: strings, numbers with "
                "limits and units, booleans, enumerations, flags, colours, fonts, files, "
                "dates and nested properties.",
                "wxPropertyGrid", "wxPropertyGridManager", "wxPropertyGridPage", "wxPGProperty",
                "wxPropertyCategory", "wxStringProperty", "wxIntProperty", "wxFloatProperty",
                "wxBoolProperty", "wxEnumProperty", "wxFlagsProperty", "wxColourProperty",
                "wxFontProperty", "wxFileProperty", "wxDateProperty", "wxPGChoices",
                "wxPropertyGridEvent");

}  // namespace
