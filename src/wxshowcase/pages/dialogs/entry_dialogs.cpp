#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/choicdlg.h>
#include <wx/creddlg.h>
#include <wx/log.h>
#include <wx/numdlg.h>
#include <wx/rearrangectrl.h>
#include <wx/textdlg.h>

namespace {

using namespace wxshowcase;

wxArrayString Languages()
{
    wxArrayString languages;
    for (const char* name : {"C++", "Python", "Rust", "Go", "Kotlin", "Swift", "Haskell"})
        languages.push_back(name);
    return languages;
}

class EntryDialogsPage : public ui::DemoPage {
public:
    explicit EntryDialogsPage(wxWindow* parent);
};

EntryDialogsPage::EntryDialogsPage(wxWindow* parent) : DemoPage(parent)
{
    const auto add = [](wxStaticBoxSizer* section, const wxString& label,
                            std::function<void()> action) {
        section->Add(ui::ActionButton(Box(section), label, std::move(action)), ui::Cell());
    };

    // --- Text --------------------------------------------------------------
    auto* text = AddSection("wxTextEntryDialog and wxPasswordEntryDialog", wxHORIZONTAL);
    add(text, "One line", [this] {
        wxTextEntryDialog dialog(this, "What is your name?", "wxTextEntryDialog", "World");
        dialog.SetMaxLength(20);
        if (dialog.ShowModal() == wxID_OK)
            wxLogMessage("Hello, %s!", dialog.GetValue());
    });
    add(text, "Letters only, upper case", [this] {
        wxTextEntryDialog dialog(this, "Enter a product code (letters only):",
                                 "wxTextEntryDialog");
        dialog.SetTextValidator(wxFILTER_ALPHA);  // refuses anything else
        dialog.ForceUpper();
        if (dialog.ShowModal() == wxID_OK)
            wxLogMessage("Code: %s", dialog.GetValue());
    });
    add(text, "Several lines", [this] {
        wxTextEntryDialog dialog(this, "Enter a comment:", "wxTextEntryDialog",
                                 "First line\nSecond line", wxOK | wxCANCEL | wxTE_MULTILINE);
        if (dialog.ShowModal() == wxID_OK)
            wxLogMessage("%d line(s) entered", dialog.GetValue().Freq('\n') + 1);
    });
    add(text, "Password", [this] {
        wxPasswordEntryDialog dialog(this, "Enter the password:", "wxPasswordEntryDialog");
        if (dialog.ShowModal() == wxID_OK)
            wxLogMessage("A password of %zu characters was entered", dialog.GetValue().length());
    });
    add(text, "User name and password", [this] {
        wxCredentialEntryDialog dialog(this, "Sign in to the example server",
                                       "wxCredentialEntryDialog",
                                       wxWebCredentials("guest"));
        if (dialog.ShowModal() == wxID_OK) {
            // The password is a wxSecretValue: it is wiped from memory when
            // the object is destroyed.
            const wxWebCredentials credentials = dialog.GetCredentials();
            wxLogMessage("User \"%s\", password of %zu bytes", credentials.GetUser(),
                         credentials.GetPassword().GetSize());
        }
    });

    // --- Numbers -----------------------------------------------------------
    auto* numbers = AddSection("wxNumberEntryDialog", wxHORIZONTAL);
    add(numbers, "Number between 1 and 100", [this] {
        wxNumberEntryDialog dialog(this, "How many copies do you need?", "Copies:",
                                   "wxNumberEntryDialog", 2, 1, 100);
        if (dialog.ShowModal() == wxID_OK)
            wxLogMessage("%ld copies", dialog.GetValue());
    });
    add(numbers, "wxGetNumberFromUser()", [this] {
        // The function form: one call, -1 if the user cancelled.
        const long zoom = wxGetNumberFromUser("Choose the zoom level.", "Percent:",
                                              "wxGetNumberFromUser", 100, 10, 400, this);
        if (zoom != -1)
            wxLogMessage("Zoom: %ld%%", zoom);
    });

    // --- Choices -----------------------------------------------------------
    auto* choices = AddSection("wxSingleChoiceDialog, wxMultiChoiceDialog and wxRearrangeDialog",
                               wxHORIZONTAL);
    add(choices, "One of several", [this] {
        wxSingleChoiceDialog dialog(this, "Which language do you use most?",
                                    "wxSingleChoiceDialog", Languages());
        dialog.SetSelection(0);
        if (dialog.ShowModal() == wxID_OK)
            wxLogMessage("Chosen: %s (item %d)", dialog.GetStringSelection(),
                         dialog.GetSelection());
    });
    add(choices, "Several of several", [this] {
        wxMultiChoiceDialog dialog(this, "Which languages do you know?", "wxMultiChoiceDialog",
                                   Languages());
        wxArrayInt selected;
        selected.push_back(0);
        selected.push_back(1);
        dialog.SetSelections(selected);
        if (dialog.ShowModal() == wxID_OK) {
            wxString names;
            const wxArrayString all = Languages();
            for (const int index : dialog.GetSelections())
                names += (names.empty() ? "" : ", ") + all[static_cast<size_t>(index)];
            wxLogMessage("Chosen: %s", names.empty() ? wxString("nothing") : names);
        }
    });
    add(choices, "Choose and order", [this] {
        const wxArrayString columns = Languages();
        wxArrayInt order;
        for (int n = 0; n < static_cast<int>(columns.size()); ++n)
            order.push_back(n < 4 ? n : ~n);  // ~n: present but unchecked
        wxRearrangeDialog dialog(this, "Check the columns to show and put them in order.",
                                 "wxRearrangeDialog", order, columns);
        if (dialog.ShowModal() == wxID_OK) {
            wxString names;
            for (const int n : dialog.GetOrder()) {
                if (n >= 0)
                    names += (names.empty() ? "" : ", ") + columns[static_cast<size_t>(n)];
            }
            wxLogMessage("Shown, in this order: %s", names);
        }
    });
    add(choices, "wxGetSingleChoiceIndex()", [this] {
        const int index = wxGetSingleChoiceIndex("Pick one.", "wxGetSingleChoiceIndex",
                                                 Languages(), this);
        if (index == -1)
            wxLogMessage("Cancelled");
        else
            wxLogMessage("Index %d", index);
    });
}

WXSHOWCASE_PAGE(EntryDialogsPage, core::category::kDialogs, 20, "Entry and choice dialogs",
                "Ready-made dialogs asking for a text, a password, credentials, a number or a "
                "choice among several items.",
                "wxTextEntryDialog", "wxPasswordEntryDialog", "wxCredentialEntryDialog",
                "wxWebCredentials", "wxSecretValue", "wxNumberEntryDialog",
                "wxSingleChoiceDialog", "wxMultiChoiceDialog", "wxRearrangeDialog");

}  // namespace
