#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/dialog.h>
#include <wx/ffile.h>
#include <wx/log.h>
#include <wx/menu.h>
#include <wx/radiobut.h>
#include <wx/slider.h>
#include <wx/spinctrl.h>
#include <wx/xrc/xmlres.h>

#include <memory>

namespace {

using namespace wxshowcase;

class XrcPage : public wxPanel {
public:
    explicit XrcPage(wxWindow* parent);

private:
    void Greet();
    void ShowMenu();

    wxPanel* m_panel = nullptr;
};

XrcPage::XrcPage(wxWindow* parent) : wxPanel(parent)
{
    const wxString file = ui::DataPath("xrc/demo.xrc");

    // The global resource object is told once which handlers to use (here
    // all the standard ones) and which files to load.
    static bool loaded = false;
    if (!loaded) {
        wxXmlResource::Get()->InitAllHandlers();
        loaded = wxXmlResource::Get()->Load(file);
    }

    auto* left = new wxStaticBoxSizer(wxVERTICAL, this, "The panel created from the XRC file");
    if (loaded)
        m_panel = wxXmlResource::Get()->LoadPanel(left->GetStaticBox(), "showcase_panel");
    if (m_panel) {
        left->Add(m_panel, wxSizerFlags(1).Expand());
        // XRCID() gives the numeric ID of a name used in the XRC file...
        m_panel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { Greet(); }, XRCID("greet_button"));
        m_panel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ShowMenu(); },
                      XRCID("menu_button"));
    } else {
        left->Add(ui::Note(left->GetStaticBox(), "data/xrc/demo.xrc could not be loaded."),
                  wxSizerFlags().Border());
    }

    // The XRC source, for comparison.
    auto* right = new wxStaticBoxSizer(wxVERTICAL, this, "data/xrc/demo.xrc");
    auto* source = ui::NewOutput(right->GetStaticBox(), 12);
    wxString contents;
    wxFFile xrc;
    {
        const wxLogNull quiet;
        if (xrc.Open(file))
            xrc.ReadAll(&contents, wxConvUTF8);
    }
    source->ChangeValue(contents);
    right->Add(source, ui::Fill(1));

    auto* sizer = new wxBoxSizer(wxHORIZONTAL);
    sizer->Add(left, ui::Fill(1));
    sizer->Add(right, ui::Fill(1));
    SetSizer(sizer);
}

void XrcPage::Greet()
{
    // ... and XRCCTRL() finds a control by name, with the right type.
    const wxString name = XRCCTRL(*m_panel, "name_text", wxTextCtrl)->GetValue();
    const wxString greeting = XRCCTRL(*m_panel, "greeting_choice", wxChoice)->GetStringSelection();
    const int count = XRCCTRL(*m_panel, "count_spin", wxSpinCtrl)->GetValue();
    const int enthusiasm = XRCCTRL(*m_panel, "enthusiasm_slider", wxSlider)->GetValue();

    wxString line = wxString::Format("%s, %s%s", greeting, name,
                                     enthusiasm ? wxString('!', static_cast<size_t>(enthusiasm))
                                                : wxString("."));
    if (XRCCTRL(*m_panel, "upper_check", wxCheckBox)->GetValue())
        line.MakeUpper();
    wxString text;
    for (int i = 0; i < count; ++i)
        text += (i ? "\n" : "") + line;

    if (XRCCTRL(*m_panel, "dialog_radio", wxRadioButton)->GetValue()) {
        // Dialogs come from the same file.
        wxDialog dialog;
        if (wxXmlResource::Get()->LoadDialog(&dialog, this, "showcase_dialog")) {
            XRCCTRL(dialog, "result_text", wxTextCtrl)->SetValue(text);
            dialog.GetSizer()->SetSizeHints(&dialog);
            dialog.CentreOnParent();
            dialog.ShowModal();
        }
    } else {
        wxLogMessage("%s", line);
    }
}

void XrcPage::ShowMenu()
{
    // Menus (and menu bars and toolbars) can be defined in XRC as well.
    const std::unique_ptr<wxMenu> menu(wxXmlResource::Get()->LoadMenu("showcase_menu"));
    if (!menu)
        return;
    auto* upper = XRCCTRL(*m_panel, "upper_check", wxCheckBox);
    auto* enthusiasm = XRCCTRL(*m_panel, "enthusiasm_slider", wxSlider);
    menu->Check(XRCID("menu_upper"), upper->GetValue());
    menu->Check(enthusiasm->GetValue() > 1 ? XRCID("menu_excited") : XRCID("menu_calm"), true);

    const int id = m_panel->GetPopupMenuSelectionFromUser(*menu);
    if (id == XRCID("menu_reset")) {
        XRCCTRL(*m_panel, "name_text", wxTextCtrl)->SetValue("World");
        XRCCTRL(*m_panel, "greeting_choice", wxChoice)->SetSelection(0);
        XRCCTRL(*m_panel, "count_spin", wxSpinCtrl)->SetValue(1);
        enthusiasm->SetValue(1);
        upper->SetValue(false);
    } else if (id == XRCID("menu_upper")) {
        upper->SetValue(!upper->GetValue());
    } else if (id == XRCID("menu_calm")) {
        enthusiasm->SetValue(0);
    } else if (id == XRCID("menu_excited")) {
        enthusiasm->SetValue(3);
    }
}

WXSHOWCASE_PAGE(XrcPage, core::category::kFrameworks, 80, "XML resources (XRC)",
                "A panel, a dialog and a menu described in an XML file and loaded at run "
                "time, with the C++ code reaching the controls by name.",
                "wxXmlResource", "wxXmlResourceHandler", "wxPanel", "wxDialog", "wxMenu");

}  // namespace
