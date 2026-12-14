#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/artprov.h>
#include <wx/bookctrl.h>
#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/dialog.h>
#include <wx/log.h>
#include <wx/msgdlg.h>
#include <wx/preferences.h>
#include <wx/propdlg.h>
#include <wx/radiobut.h>
#include <wx/spinctrl.h>
#include <wx/valgen.h>
#include <wx/valnum.h>
#include <wx/valtext.h>
#include <wx/wizard.h>

#include <memory>

namespace {

using namespace wxshowcase;

// --- A dialog whose controls are filled and read by validators -------------

struct Account {
    wxString user = "ada";
    wxString email = "ada@example.org";
    int age = 36;
    double balance = 1024.5;
    bool newsletter = true;
    int plan = 1;
};

class AccountDialog : public wxDialog {
public:
    AccountDialog(wxWindow* parent, Account& account)
        : wxDialog(parent, wxID_ANY, "Dialog with validators", wxDefaultPosition, wxDefaultSize,
                   wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER)
    {
        auto* grid = new wxFlexGridSizer(2, FromDIP(wxSize(8, 8)));
        grid->AddGrowableCol(1, 1);
        const auto addRow = [&](const wxString& label, wxWindow* control) {
            grid->Add(new wxStaticText(this, wxID_ANY, label), wxSizerFlags().CentreVertical());
            grid->Add(control, wxSizerFlags().Expand());
        };

        // Each validator is given the address of the variable it transfers
        // the value of its control from and to.
        wxTextValidator userValidator(wxFILTER_ALPHANUMERIC | wxFILTER_EMPTY, &account.user);
        addRow("&User name (letters and digits):",
               new wxTextCtrl(this, wxID_ANY, wxString(), wxDefaultPosition,
                              FromDIP(wxSize(220, -1)), 0, userValidator));

        wxTextValidator emailValidator(wxFILTER_EXCLUDE_CHAR_LIST | wxFILTER_EMPTY,
                                       &account.email);
        emailValidator.SetCharExcludes(" ,;");
        addRow("&E-mail (no spaces):", new wxTextCtrl(this, wxID_ANY, wxString(),
                                                      wxDefaultPosition, wxDefaultSize, 0,
                                                      emailValidator));

        wxIntegerValidator<int> ageValidator(&account.age);
        ageValidator.SetRange(18, 120);
        addRow("&Age (18 to 120):", new wxTextCtrl(this, wxID_ANY, wxString(), wxDefaultPosition,
                                                   wxDefaultSize, wxTE_RIGHT, ageValidator));

        wxFloatingPointValidator<double> balanceValidator(
            2, &account.balance, wxNUM_VAL_THOUSANDS_SEPARATOR | wxNUM_VAL_ZERO_AS_BLANK);
        balanceValidator.SetMin(0.0);
        addRow("&Balance (2 decimals):",
               new wxTextCtrl(this, wxID_ANY, wxString(), wxDefaultPosition, wxDefaultSize,
                              wxTE_RIGHT, balanceValidator));

        auto* plan = new wxChoice(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, 0, nullptr, 0,
                                  wxGenericValidator(&account.plan));
        for (const char* name : {"Free", "Standard", "Premium"})
            plan->Append(name);
        addRow("&Plan:", plan);

        auto* newsletter = new wxCheckBox(this, wxID_ANY, "Subscribe to the &newsletter",
                                          wxDefaultPosition, wxDefaultSize, 0,
                                          wxGenericValidator(&account.newsletter));

        auto* sizer = new wxBoxSizer(wxVERTICAL);
        sizer->Add(grid, wxSizerFlags(1).Expand().DoubleBorder());
        sizer->Add(newsletter, wxSizerFlags().DoubleBorder(wxLEFT | wxRIGHT | wxBOTTOM));
        // The buttons in the order of the platform, below a separator line.
        sizer->Add(CreateSeparatedButtonSizer(wxOK | wxCANCEL | wxHELP),
                   wxSizerFlags().Expand().Border());
        SetSizerAndFit(sizer);

        Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            wxMessageBox("OK validates all the fields, shows what is wrong and only closes "
                         "the dialog when everything is right.",
                         "Help", wxOK | wxICON_INFORMATION, this);
        }, wxID_HELP);
    }
};

// --- wxPropertySheetDialog: a dialog made of pages -------------------------

class SettingsDialog : public wxPropertySheetDialog {
public:
    explicit SettingsDialog(wxWindow* parent)
    {
        SetSheetStyle(wxPROPSHEET_DEFAULT);
        Create(parent, wxID_ANY, "wxPropertySheetDialog");
        CreateButtons(wxOK | wxCANCEL | wxAPPLY);

        wxBookCtrlBase* book = GetBookCtrl();
        book->AddPage(NewPage(book, {"Open the last document at start-up",
                                     "Check for updates automatically"}),
                      "General");
        book->AddPage(NewPage(book, {"Show line numbers", "Highlight the current line",
                                     "Wrap long lines"}),
                      "Editor");
        book->AddPage(NewPage(book, {"Use a proxy server"}), "Network");
        LayoutDialog();
    }

private:
    static wxWindow* NewPage(wxWindow* parent, std::initializer_list<const char*> options)
    {
        auto* page = new wxPanel(parent);
        auto* sizer = new wxBoxSizer(wxVERTICAL);
        for (const char* option : options)
            sizer->Add(new wxCheckBox(page, wxID_ANY, option), wxSizerFlags().DoubleBorder());
        page->SetSizer(sizer);
        return page;
    }
};

// --- wxWizard ---------------------------------------------------------------

void RunWizard(wxWindow* parent)
{
    wxWizard wizard(parent, wxID_ANY, "wxWizard",
                    wxArtProvider::GetBitmapBundle(wxART_HELP_BOOK, wxART_OTHER, wxSize(96, 96)));

    const auto newPage = [&wizard](const wxString& text) {
        auto* page = new wxWizardPageSimple(&wizard);
        auto* sizer = new wxBoxSizer(wxVERTICAL);
        sizer->Add(new wxStaticText(page, wxID_ANY, text), wxSizerFlags().Border());
        page->SetSizer(sizer);
        return page;
    };

    wxWizardPageSimple* welcome = newPage("This wizard creates an imaginary project.\n\n"
                                          "Press Next to continue.");
    wxWizardPageSimple* details = newPage("Choose a name for the project:");
    auto* name = new wxTextCtrl(details, wxID_ANY, "my-project");
    details->GetSizer()->Add(name, wxSizerFlags().Expand().Border());
    auto* library = new wxRadioButton(details, wxID_ANY, "Library", wxDefaultPosition,
                                      wxDefaultSize, wxRB_GROUP);
    details->GetSizer()->Add(library, wxSizerFlags().Border());
    details->GetSizer()->Add(new wxRadioButton(details, wxID_ANY, "Application"),
                             wxSizerFlags().Border());
    wxWizardPageSimple* finish = newPage("Everything is ready.\n\nPress Finish to create "
                                         "the project.");

    // Pages of a simple wizard follow each other in a fixed order.
    (*welcome).Chain(details).Chain(finish);
    wizard.GetPageAreaSizer()->Add(welcome);

    // Leaving a page can be refused, e.g. while its contents are invalid.
    wizard.Bind(wxEVT_WIZARD_PAGE_CHANGING, [&](wxWizardEvent& event) {
        if (event.GetPage() == details && event.GetDirection() && name->IsEmpty()) {
            wxMessageBox("The project needs a name.", "wxWizard", wxOK | wxICON_WARNING, &wizard);
            event.Veto();
        }
    });
    wizard.Bind(wxEVT_WIZARD_PAGE_CHANGED, [&](wxWizardEvent& event) {
        wxLogMessage("wxEVT_WIZARD_PAGE_CHANGED: now on page %d",
                     event.GetPage() == welcome ? 1 : event.GetPage() == details ? 2 : 3);
    });

    if (wizard.RunWizard(welcome)) {
        wxLogMessage("Wizard finished: %s \"%s\"", library->GetValue() ? "library" : "application",
                     name->GetValue());
    } else {
        wxLogMessage("Wizard cancelled");
    }
}

// --- wxPreferencesEditor ----------------------------------------------------

// A page of the preferences: the stock "General" page with our own contents.
class GeneralPreferences : public wxStockPreferencesPage {
public:
    GeneralPreferences() : wxStockPreferencesPage(Kind_General) {}

    wxWindow* CreateWindow(wxWindow* parent) override
    {
        auto* page = new wxPanel(parent);
        auto* sizer = new wxBoxSizer(wxVERTICAL);
        auto* check = new wxCheckBox(page, wxID_ANY, "Restore the last session at start-up");
        sizer->Add(check, wxSizerFlags().DoubleBorder());
        sizer->Add(new wxCheckBox(page, wxID_ANY, "Show tips at start-up"),
                   wxSizerFlags().DoubleBorder(wxLEFT | wxRIGHT | wxBOTTOM));
        page->SetSizer(sizer);

        // On platforms where preferences have no OK button (macOS, GNOME),
        // changes must be applied as soon as they are made.
        check->Bind(wxEVT_CHECKBOX, [](wxCommandEvent& event) {
            if (wxPreferencesEditor::ShouldApplyChangesImmediately())
                wxLogMessage("Applied at once: restore session = %d", event.IsChecked());
        });
        return page;
    }
};

class AdvancedPreferences : public wxStockPreferencesPage {
public:
    AdvancedPreferences() : wxStockPreferencesPage(Kind_Advanced) {}

    wxWindow* CreateWindow(wxWindow* parent) override
    {
        auto* page = new wxPanel(parent);
        auto* sizer = new wxFlexGridSizer(2, page->FromDIP(wxSize(8, 8)));
        sizer->Add(new wxStaticText(page, wxID_ANY, "Undo levels:"),
                   wxSizerFlags().CentreVertical().DoubleBorder(wxLEFT | wxTOP));
        sizer->Add(new wxSpinCtrl(page, wxID_ANY, "100"), wxSizerFlags().DoubleBorder(wxTOP | wxRIGHT));
        page->SetSizer(sizer);
        return page;
    }
};

class CustomDialogsPage : public ui::DemoPage {
public:
    explicit CustomDialogsPage(wxWindow* parent);

private:
    Account m_account;
    std::unique_ptr<wxPreferencesEditor> m_preferences;
};

CustomDialogsPage::CustomDialogsPage(wxWindow* parent) : DemoPage(parent)
{
    const auto add = [](wxStaticBoxSizer* section, const wxString& label,
                            std::function<void()> action) {
        section->Add(ui::ActionButton(Box(section), label, std::move(action)), ui::Cell());
    };

    auto* validators = AddSection("wxDialog with wxValidator-derived classes");
    validators->Add(ui::Note(Box(validators),
                             "Validators restrict what can be typed, check the values when OK "
                             "is pressed\nand copy them between the controls and the "
                             "variables of the program."),
                    wxSizerFlags().Border());
    validators->Add(ui::ActionButton(Box(validators), "Edit the account...", [this] {
        AccountDialog dialog(this, m_account);
        // ShowModal() calls TransferDataToWindow() first and, when OK is
        // pressed, Validate() and TransferDataFromWindow().
        if (dialog.ShowModal() == wxID_OK) {
            static const char* const plans[] = {"Free", "Standard", "Premium"};
            wxLogMessage("Account: user=%s, e-mail=%s, age=%d, balance=%.2f, plan=%s, "
                         "newsletter=%s",
                         m_account.user, m_account.email, m_account.age, m_account.balance,
                         plans[m_account.plan], m_account.newsletter ? "yes" : "no");
        } else {
            wxLogMessage("Cancelled: the account is unchanged");
        }
    }),
                    wxSizerFlags().Border());

    auto* multi = AddSection("Dialogs with several pages", wxHORIZONTAL);
    add(multi, "wxPropertySheetDialog...", [this] {
        SettingsDialog dialog(this);
        dialog.Bind(wxEVT_BUTTON, [](wxCommandEvent&) { wxLogMessage("Apply pressed"); },
                    wxID_APPLY);
        wxLogMessage("wxPropertySheetDialog closed with %s",
                     dialog.ShowModal() == wxID_OK ? "OK" : "Cancel");
    });
    add(multi, "wxWizard...", [this] { RunWizard(this); });
    add(multi, "wxPreferencesEditor...", [this] {
        // The preferences window follows the conventions of the platform:
        // modal with OK/Cancel under Windows, modeless and applying changes
        // immediately elsewhere. It must therefore outlive this function.
        if (!m_preferences) {
            m_preferences = std::make_unique<wxPreferencesEditor>();
            m_preferences->AddPage(new GeneralPreferences);
            m_preferences->AddPage(new AdvancedPreferences);
        }
        m_preferences->Show(this);
        wxLogMessage("wxPreferencesEditor: %s",
                     wxPreferencesEditor::ShownModally() ? "was shown as a modal dialog"
                                                          : "is a modeless window");
    });

    auto* modality = AddSection("Modal, modeless and window-modal", wxHORIZONTAL);
    add(modality, "Modeless dialog", [this] {
        // A modeless dialog is created on the heap and destroys itself.
        auto* dialog = new wxDialog(this, wxID_ANY, "Modeless dialog", wxDefaultPosition,
                                    wxDefaultSize, wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER);
        auto* sizer = new wxBoxSizer(wxVERTICAL);
        sizer->Add(new wxStaticText(dialog, wxID_ANY,
                                    "The main window stays usable while this dialog is open."),
                   wxSizerFlags().DoubleBorder());
        sizer->Add(dialog->CreateStdDialogButtonSizer(wxCLOSE), wxSizerFlags().Expand().Border());
        dialog->SetSizerAndFit(sizer);
        dialog->Bind(wxEVT_BUTTON, [dialog](wxCommandEvent&) { dialog->Destroy(); }, wxID_CLOSE);
        dialog->Bind(wxEVT_CLOSE_WINDOW, [dialog](wxCloseEvent&) { dialog->Destroy(); });
        dialog->Show();
    });
    add(modality, "Window-modal dialog", [this] {
        // Blocks only its parent window (a "sheet" on macOS) and reports the
        // result to a function instead of returning it.
        auto* dialog = new wxMessageDialog(wxGetTopLevelParent(this),
                                           "Only this window is blocked.", "Window-modal",
                                           wxOK | wxCANCEL);
        dialog->ShowWindowModalThenDo([dialog](int result) {
            wxLogMessage("Window-modal dialog closed with %s",
                         result == wxID_OK ? "OK" : "Cancel");
            dialog->Destroy();
        });
    });
}

WXSHOWCASE_PAGE(CustomDialogsPage, core::category::kDialogs, 40, "Custom dialogs and validators",
                "Dialogs written by the program: data exchange and checking with validators, "
                "property sheets, wizards, the platform-conforming preferences editor, and "
                "the kinds of modality.",
                "wxDialog", "wxValidator", "wxTextValidator", "wxIntegerValidator",
                "wxFloatingPointValidator", "wxGenericValidator", "wxPropertySheetDialog",
                "wxWizard", "wxWizardPageSimple", "wxWizardEvent", "wxPreferencesEditor",
                "wxStockPreferencesPage");

}  // namespace
