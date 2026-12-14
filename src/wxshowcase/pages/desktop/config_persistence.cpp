#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/checkbox.h>
#include <wx/combobox.h>
#include <wx/config.h>
#include <wx/fileconf.h>
#include <wx/log.h>
#include <wx/notebook.h>
#include <wx/persist/bookctrl.h>
#include <wx/persist/checkbox.h>
#include <wx/persist/combobox.h>
#include <wx/persist/radiobut.h>
#include <wx/radiobut.h>
#include <wx/sstream.h>
#include <wx/treectrl.h>

namespace {

using namespace wxshowcase;

class ConfigPage : public wxPanel {
public:
    explicit ConfigPage(wxWindow* parent);

private:
    void FillTree();
    void AddGroup(wxConfigBase* config, const wxTreeItemId& parent);
    void ShowIni();

    wxTreeCtrl* m_tree = nullptr;
    wxTextCtrl* m_key = nullptr;
    wxTextCtrl* m_value = nullptr;
    wxTextCtrl* m_ini = nullptr;
};

ConfigPage::ConfigPage(wxWindow* parent) : wxPanel(parent)
{
    // --- wxConfig ----------------------------------------------------------
    auto* left = new wxStaticBoxSizer(wxVERTICAL, this, "wxConfig: the settings of this program");
    wxWindow* box = left->GetStaticBox();
    m_tree = new wxTreeCtrl(box, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                            wxTR_DEFAULT_STYLE | wxTR_HIDE_ROOT);
    m_key = new wxTextCtrl(box, wxID_ANY, "/Demo/Greeting");
    m_value = new wxTextCtrl(box, wxID_ANY, "Hello");

    auto* grid = new wxFlexGridSizer(2, FromDIP(wxSize(8, 4)));
    grid->AddGrowableCol(1, 1);
    grid->Add(ui::Label(box, "Key:"), wxSizerFlags().CentreVertical());
    grid->Add(m_key, wxSizerFlags().Expand());
    grid->Add(ui::Label(box, "Value:"), wxSizerFlags().CentreVertical());
    grid->Add(m_value, wxSizerFlags().Expand());

    auto* buttons = new wxWrapSizer(wxHORIZONTAL, wxREMOVE_LEADING_SPACES);
    buttons->Add(ui::ActionButton(box, "Write", [this] {
                     wxConfigBase* config = wxConfigBase::Get();
                     const wxString value = m_value->GetValue();
                     // Values are typed: numbers and booleans are stored as such.
                     long number = 0;
                     double real = 0;
                     if (value.ToLong(&number))
                         config->Write(m_key->GetValue(), number);
                     else if (value.ToCDouble(&real))
                         config->Write(m_key->GetValue(), real);
                     else if (value == "true" || value == "false")
                         config->Write(m_key->GetValue(), value == "true");
                     else
                         config->Write(m_key->GetValue(), value);
                     config->Flush();  // otherwise written when the program exits
                     FillTree();
                 }),
                 wxSizerFlags().Border(wxRIGHT));
    buttons->Add(ui::ActionButton(box, "Read", [this] {
                     // The second argument is returned when the key is absent.
                     const wxString value =
                         wxConfigBase::Get()->Read(m_key->GetValue(), "(not set)");
                     wxLogMessage("%s = %s", m_key->GetValue(), value);
                     m_value->SetValue(value);
                 }),
                 wxSizerFlags().Border(wxRIGHT));
    buttons->Add(ui::ActionButton(box, "Delete", [this] {
                     wxConfigBase* config = wxConfigBase::Get();
                     const wxString key = m_key->GetValue();
                     if (config->HasGroup(key))
                         config->DeleteGroup(key);
                     else
                         config->DeleteEntry(key);
                     FillTree();
                 }),
                 wxSizerFlags().Border(wxRIGHT));
    buttons->Add(ui::ActionButton(box, "Refresh", [this] { FillTree(); }));

    left->Add(m_tree, ui::Fill(1));
    left->Add(grid, wxSizerFlags().Expand().Border(wxLEFT | wxRIGHT));
    left->Add(buttons, wxSizerFlags().Border());
#ifdef __WXMSW__
    const wxString where = "HKEY_CURRENT_USER\\Software\\wxshowcase\\wxshowcase in the registry";
#else
    const wxString where = wxFileConfig::GetLocalFileName("wxshowcase", wxCONFIG_USE_XDG);
#endif
    left->Add(ui::Note(box, "Stored in " + where), wxSizerFlags().Border(wxLEFT | wxRIGHT | wxBOTTOM));

    m_tree->Bind(wxEVT_TREE_SEL_CHANGED, [this](wxTreeEvent& event) {
        // Rebuild the full key from the item and its ancestors.
        wxString path;
        for (wxTreeItemId item = event.GetItem(); item.IsOk() && item != m_tree->GetRootItem();
             item = m_tree->GetItemParent(item))
            path = "/" + m_tree->GetItemText(item).BeforeFirst('=').Strip(wxString::both) + path;
        if (!path.empty())
            m_key->SetValue(path);
    });

    // --- wxFileConfig in memory --------------------------------------------
    auto* middle = new wxStaticBoxSizer(wxVERTICAL, this, "wxFileConfig: the same API on any stream");
    m_ini = ui::NewOutput(middle->GetStaticBox(), 8);
    middle->Add(m_ini, ui::Fill(1));
    middle->Add(ui::Note(middle->GetStaticBox(), "A configuration built in memory and saved "
                                                 "to a string."),
                wxSizerFlags().Border(wxLEFT | wxRIGHT | wxBOTTOM));

    // --- wxPersistenceManager ----------------------------------------------
    auto* right = new wxStaticBoxSizer(wxVERTICAL, this, "wxPersistenceManager");
    wxWindow* persist = right->GetStaticBox();
    right->Add(ui::Note(persist, "These controls come back as they were\nleft when the program "
                                 "was closed:"),
               wxSizerFlags().Border());

    // All it takes is a unique name and one call per window.
    auto* book = new wxNotebook(persist, wxID_ANY, wxDefaultPosition, wxDefaultSize, 0,
                                "ConfigPageBook");
    for (const char* title : {"First", "Second", "Third"}) {
        auto* page = new wxPanel(book);
        new wxStaticText(page, wxID_ANY, wxString::Format("The %s tab", wxString(title).Lower()),
                         FromDIP(wxPoint(12, 12)));
        book->AddPage(page, title);
    }
    wxPersistentRegisterAndRestore(book);
    right->Add(book, ui::Fill(1));

    auto* check = new wxCheckBox(persist, wxID_ANY, "A check box", wxDefaultPosition,
                                 wxDefaultSize, 0, wxDefaultValidator, "ConfigPageCheck");
    wxPersistentRegisterAndRestore(check);
    right->Add(check, wxSizerFlags().Border());

    auto* radioRow = new wxBoxSizer(wxHORIZONTAL);
    const char* const radioNames[] = {"ConfigPageRadio1", "ConfigPageRadio2", "ConfigPageRadio3"};
    for (int i = 0; i < 3; ++i) {
        auto* radio = new wxRadioButton(persist, wxID_ANY, wxString::Format("Option %d", i + 1),
                                        wxDefaultPosition, wxDefaultSize, i == 0 ? wxRB_GROUP : 0,
                                        wxDefaultValidator, radioNames[i]);
        radioRow->Add(radio, wxSizerFlags().Border(wxRIGHT));
        // Registering the first button of the group covers all of it.
        if (i == 0)
            wxPersistentRegisterAndRestore(radio);
    }
    right->Add(radioRow, wxSizerFlags().Border());

    // A combo box remembers what was entered into it (press Enter).
    auto* combo = new wxComboBox(persist, wxID_ANY, wxString(), wxDefaultPosition, wxDefaultSize,
                                 0, nullptr, wxTE_PROCESS_ENTER, wxDefaultValidator,
                                 "ConfigPageCombo");
    combo->SetHint("Type and press Enter");
    wxPersistentRegisterAndRestore(combo);
    combo->Bind(wxEVT_TEXT_ENTER, [combo](wxCommandEvent&) {
        const wxString text = combo->GetValue();
        if (!text.empty() && combo->FindString(text) == wxNOT_FOUND)
            combo->Insert(text, 0);
        combo->SetValue(wxString());
    });
    right->Add(combo, ui::Fill());
    right->Add(ui::ActionButton(persist, "Save their state now", [this, book, check, combo] {
                   // Normally this happens when the windows are destroyed.
                   wxPersistenceManager& manager = wxPersistenceManager::Get();
                   manager.Save(book);
                   manager.Save(check);
                   manager.Save(combo);
                   wxConfigBase::Get()->Flush();
                   FillTree();
                   wxLogMessage("State saved below /Persistent_Options in the configuration");
               }),
               wxSizerFlags().Border());

    auto* sizer = new wxBoxSizer(wxHORIZONTAL);
    sizer->Add(left, ui::Fill(4));
    sizer->Add(middle, ui::Fill(3));
    sizer->Add(right, ui::Fill(3));
    SetSizer(sizer);

    FillTree();
    ShowIni();
}

void ConfigPage::FillTree()
{
    m_tree->DeleteAllItems();
    const wxTreeItemId root = m_tree->AddRoot("/");
    wxConfigBase* config = wxConfigBase::Get();
    // Restores the current path of the config object when destroyed.
    const wxConfigPathChanger restore(config, "/");
    AddGroup(config, root);
    m_tree->ExpandAll();
}

void ConfigPage::AddGroup(wxConfigBase* config, const wxTreeItemId& parent)
{
    wxString name;
    long cookie = 0;
    // The entries of the current group...
    for (bool more = config->GetFirstEntry(name, cookie); more;
         more = config->GetNextEntry(name, cookie)) {
        wxString value = config->Read(name, wxString());
        if (value.length() > 60)
            value = value.Left(57) + "...";
        m_tree->AppendItem(parent, name + " = " + value);
    }
    // ... then its subgroups, recursively.
    wxArrayString groups;
    for (bool more = config->GetFirstGroup(name, cookie); more;
         more = config->GetNextGroup(name, cookie))
        groups.push_back(name);
    for (const wxString& group : groups) {
        const wxTreeItemId item = m_tree->AppendItem(parent, group);
        m_tree->SetItemBold(item);
        const wxString previous = config->GetPath();
        config->SetPath(group);
        AddGroup(config, item);
        config->SetPath(previous);
    }
}

void ConfigPage::ShowIni()
{
    // A config object not connected to any file.
    wxStringInputStream empty{wxString()};
    wxFileConfig config(empty);
    config.Write("/Window/Width", 1024L);
    config.Write("/Window/Height", 768L);
    config.Write("/Window/Maximized", false);
    config.Write("/Editor/Font", "Monospace 11");
    config.Write("/Editor/TabWidth", 4L);
    config.Write("/Editor/Zoom", 1.25);
    config.Write("/Recent/File1", "notes.txt");
    config.Write("/Recent/File2", "todo.txt");

    wxString text;
    wxStringOutputStream out(&text);
    config.Save(out);
    text += wxString::Format("\n; Read back:\n;   Width  = %ld\n;   Zoom   = %g\n"
                             ";   Colour = %s (a default: the key does not exist)\n",
                             config.ReadLong("/Window/Width", 0),
                             config.ReadDouble("/Editor/Zoom", 0.0),
                             config.Read("/Editor/Colour", "blue"));
    m_ini->ChangeValue(text);
}

WXSHOWCASE_PAGE(ConfigPage, core::category::kDesktop, 60, "Configuration and persistence",
                "Reading and writing the settings of the program (registry or file, depending "
                "on the platform), the INI-like file format on any stream, and controls that "
                "remember their state by themselves.",
                "wxConfig", "wxConfigBase", "wxFileConfig", "wxConfigPathChanger",
                "wxPersistenceManager", "wxPersistentWindow");

}  // namespace
