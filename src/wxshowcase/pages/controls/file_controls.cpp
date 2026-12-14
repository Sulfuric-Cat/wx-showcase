#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/checkbox.h>
#include <wx/dirctrl.h>
#include <wx/filectrl.h>
#include <wx/log.h>
#include <wx/stdpaths.h>
#include <wx/treectrl.h>

namespace {

using namespace wxshowcase;

class FileControlsPage : public wxPanel {
public:
    explicit FileControlsPage(wxWindow* parent);
};

FileControlsPage::FileControlsPage(wxWindow* parent) : wxPanel(parent)
{
    const wxString home = wxStandardPaths::Get().GetUserConfigDir();
    const wxString filter = "All files (*.*)|*.*|Images (*.png;*.jpg;*.svg)|*.png;*.jpg;*.svg|"
                            "C++ sources (*.cpp;*.hpp;*.h)|*.cpp;*.hpp;*.h";

    // --- wxGenericDirCtrl: a tree of the file system ----------------------
    auto* left = new wxStaticBoxSizer(wxVERTICAL, this, "wxGenericDirCtrl");
    auto* dirs = new wxGenericDirCtrl(left->GetStaticBox(), wxID_ANY, home, wxDefaultPosition,
                                      wxDefaultSize,
                                      wxDIRCTRL_3D_INTERNAL | wxDIRCTRL_SHOW_FILTERS |
                                          wxDIRCTRL_EDIT_LABELS,
                                      filter);
    auto* hidden = new wxCheckBox(left->GetStaticBox(), wxID_ANY, "Show hidden files");
    hidden->Bind(wxEVT_CHECKBOX, [dirs](wxCommandEvent& event) {
        dirs->ShowHidden(event.IsChecked());
    });
    left->Add(dirs, ui::Fill(1));
    left->Add(hidden, wxSizerFlags().Border(wxLEFT | wxRIGHT | wxBOTTOM));

    dirs->Bind(wxEVT_DIRCTRL_SELECTIONCHANGED, [dirs](wxTreeEvent&) {
        wxLogMessage("wxEVT_DIRCTRL_SELECTIONCHANGED: %s", dirs->GetPath());
    });
    dirs->Bind(wxEVT_DIRCTRL_FILEACTIVATED, [dirs](wxTreeEvent&) {
        wxLogMessage("wxEVT_DIRCTRL_FILEACTIVATED: %s", dirs->GetFilePath());
    });

    // --- wxFileCtrl: the heart of a file dialog, as a control --------------
    auto* right = new wxStaticBoxSizer(wxVERTICAL, this, "wxFileCtrl");
    auto* files = new wxFileCtrl(right->GetStaticBox(), wxID_ANY, home, wxString(), filter,
                                 wxFC_OPEN | wxFC_MULTIPLE);
    right->Add(files, ui::Fill(1));

    files->Bind(wxEVT_FILECTRL_SELECTIONCHANGED, [](wxFileCtrlEvent& event) {
        // With wxFC_MULTIPLE the selection is a list: GetFiles(), not GetFile().
        const wxArrayString selected = event.GetFiles();
        wxLogMessage("wxEVT_FILECTRL_SELECTIONCHANGED: %zu file(s)%s", selected.size(),
                     selected.empty() ? wxString() : ", first: " + selected[0]);
    });
    files->Bind(wxEVT_FILECTRL_FILEACTIVATED, [](wxFileCtrlEvent& event) {
        const wxArrayString activated = event.GetFiles();
        wxLogMessage("wxEVT_FILECTRL_FILEACTIVATED: %s",
                     activated.empty() ? wxString() : activated[0]);
    });
    files->Bind(wxEVT_FILECTRL_FOLDERCHANGED, [](wxFileCtrlEvent& event) {
        wxLogMessage("wxEVT_FILECTRL_FOLDERCHANGED: %s", event.GetDirectory());
    });
    files->Bind(wxEVT_FILECTRL_FILTERCHANGED, [](wxFileCtrlEvent& event) {
        wxLogMessage("wxEVT_FILECTRL_FILTERCHANGED: filter %d", event.GetFilterIndex());
    });

    auto* sizer = new wxBoxSizer(wxHORIZONTAL);
    sizer->Add(left, ui::Fill(2));
    sizer->Add(right, ui::Fill(3));
    SetSizer(sizer);
}

WXSHOWCASE_PAGE(FileControlsPage, core::category::kControls, 70, "File browsing controls",
                "The file system as a tree and the file list of a file dialog, both embedded "
                "in a window instead of shown as dialogs.",
                "wxGenericDirCtrl", "wxFileCtrl", "wxFileCtrlEvent");

}  // namespace
