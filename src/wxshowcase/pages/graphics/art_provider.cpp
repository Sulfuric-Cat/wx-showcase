#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/artprov.h>
#include <wx/choice.h>
#include <wx/statbmp.h>
#include <wx/wupdlock.h>

namespace {

using namespace wxshowcase;

const char kLogoArtId[] = "wxshowcase-logo";

// An art provider of the program: it is asked first and supplies the bitmap
// for our own ID, leaving everything else to the providers below it.
class ShowcaseArtProvider : public wxArtProvider {
protected:
    wxBitmapBundle CreateBitmapBundle(const wxArtID& id, const wxArtClient&,
                                      const wxSize& size) override
    {
        if (id != kLogoArtId)
            return wxBitmapBundle();
        return wxBitmapBundle::FromSVGFile(ui::DataPath("images/logo.svg"),
                                           size.IsFullySpecified() ? size : wxSize(32, 32));
    }
};

const char* const kArtIds[] = {
    kLogoArtId,
    "wxART_ADD_BOOKMARK", "wxART_DEL_BOOKMARK", "wxART_CDROM", "wxART_CLOSE", "wxART_COPY",
    "wxART_CUT", "wxART_PASTE", "wxART_DELETE", "wxART_EDIT", "wxART_NEW", "wxART_NEW_DIR",
    "wxART_UNDO", "wxART_REDO", "wxART_REFRESH", "wxART_STOP", "wxART_PLUS", "wxART_MINUS",
    "wxART_TICK_MARK", "wxART_CROSS_MARK", "wxART_ERROR", "wxART_WARNING", "wxART_QUESTION",
    "wxART_INFORMATION", "wxART_TIP", "wxART_FILE_OPEN", "wxART_FILE_SAVE",
    "wxART_FILE_SAVE_AS", "wxART_PRINT", "wxART_QUIT", "wxART_FIND", "wxART_FIND_AND_REPLACE",
    "wxART_FULL_SCREEN", "wxART_NORMAL_FILE", "wxART_EXECUTABLE_FILE", "wxART_FOLDER",
    "wxART_FOLDER_OPEN", "wxART_FLOPPY", "wxART_HARDDISK", "wxART_REMOVABLE", "wxART_GO_BACK",
    "wxART_GO_FORWARD", "wxART_GO_UP", "wxART_GO_DOWN", "wxART_GO_HOME", "wxART_GO_TO_PARENT",
    "wxART_GO_DIR_UP", "wxART_GOTO_FIRST", "wxART_GOTO_LAST", "wxART_LIST_VIEW",
    "wxART_REPORT_VIEW", "wxART_HELP", "wxART_HELP_BOOK", "wxART_HELP_FOLDER",
    "wxART_HELP_PAGE", "wxART_HELP_SETTINGS", "wxART_HELP_SIDE_PANEL", "wxART_MISSING_IMAGE",
    "wxART_WX_LOGO",
};

class ArtProviderPage : public wxPanel {
public:
    explicit ArtProviderPage(wxWindow* parent);

private:
    void Populate();

    wxChoice* m_client = nullptr;
    wxChoice* m_size = nullptr;
    wxScrolled<wxPanel>* m_gallery = nullptr;
};

ArtProviderPage::ArtProviderPage(wxWindow* parent) : wxPanel(parent)
{
    // Providers form a stack; wxWidgets deletes them at exit.
    static bool pushed = false;
    if (!pushed) {
        wxArtProvider::Push(new ShowcaseArtProvider);
        pushed = true;
    }

    m_client = new wxChoice(this, wxID_ANY);
    // The client tells the provider where the bitmap is going to be used,
    // which determines its default size and sometimes its look.
    const std::pair<const char*, const char*> clients[] = {
        {"wxART_TOOLBAR", wxART_TOOLBAR},         {"wxART_MENU", wxART_MENU},
        {"wxART_BUTTON", wxART_BUTTON},           {"wxART_LIST", wxART_LIST},
        {"wxART_MESSAGE_BOX", wxART_MESSAGE_BOX}, {"wxART_CMN_DIALOG", wxART_CMN_DIALOG},
        {"wxART_FRAME_ICON", wxART_FRAME_ICON},   {"wxART_HELP_BROWSER", wxART_HELP_BROWSER},
        {"wxART_OTHER", wxART_OTHER},
    };
    for (const auto& [name, id] : clients)
        m_client->Append(name, new wxStringClientData(id));
    m_client->SetSelection(0);

    m_size = new wxChoice(this, wxID_ANY);
    m_size->Append("Default for the client", reinterpret_cast<void*>(0));
    for (const int size : {16, 24, 32, 48, 64})
        m_size->Append(wxString::Format("%d x %d", size, size),
                       reinterpret_cast<void*>(static_cast<wxIntPtr>(size)));
    m_size->SetSelection(0);

    m_gallery = new wxScrolled<wxPanel>(this, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                        wxBORDER_THEME);
    m_gallery->SetScrollRate(0, FromDIP(10));
    m_gallery->SetSizer(new wxWrapSizer(wxHORIZONTAL, wxREMOVE_LEADING_SPACES));

    auto* bar = new wxBoxSizer(wxHORIZONTAL);
    bar->Add(ui::Label(this, "Client:"), ui::Cell());
    bar->Add(m_client, ui::Cell());
    bar->Add(ui::Label(this, "Size:"), ui::Cell());
    bar->Add(m_size, ui::Cell());

    auto* sizer = new wxBoxSizer(wxVERTICAL);
    sizer->Add(bar);
    sizer->Add(m_gallery, wxSizerFlags(1).Expand().Border(wxLEFT | wxRIGHT));
    sizer->Add(ui::Note(this, "The first image comes from an art provider of this program; "
                              "the others from the platform (or from wxWidgets' built-in set)."),
               wxSizerFlags().Border());
    SetSizer(sizer);

    m_client->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) { Populate(); });
    m_size->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) { Populate(); });
    Populate();
}

void ArtProviderPage::Populate()
{
    const wxWindowUpdateLocker noUpdates(m_gallery);
    m_gallery->DestroyChildren();
    wxSizer* sizer = m_gallery->GetSizer();
    sizer->Clear();

    const wxString client =
        static_cast<wxStringClientData*>(m_client->GetClientObject(m_client->GetSelection()))
            ->GetData();
    const int dip = static_cast<int>(
        reinterpret_cast<wxIntPtr>(m_size->GetClientData(m_size->GetSelection())));
    const wxSize size = dip ? wxSize(dip, dip) : wxDefaultSize;
    const wxSize cell = FromDIP(wxSize(150, dip ? dip + 34 : 66));

    for (const char* id : kArtIds) {
        const wxBitmapBundle bundle = wxArtProvider::GetBitmapBundle(id, client, size);

        auto* item = new wxPanel(m_gallery, wxID_ANY, wxDefaultPosition, cell);
        auto* itemSizer = new wxBoxSizer(wxVERTICAL);
        itemSizer->AddStretchSpacer();
        if (bundle.IsOk())
            itemSizer->Add(new wxStaticBitmap(item, wxID_ANY, bundle), wxSizerFlags().Centre());
        else
            itemSizer->Add(ui::Note(item, "(none)"), wxSizerFlags().Centre());
        wxString name = id;
        name.StartsWith("wxART_", &name);
        auto* label = new wxStaticText(item, wxID_ANY, name, wxDefaultPosition, wxDefaultSize,
                                       wxALIGN_CENTRE_HORIZONTAL | wxST_ELLIPSIZE_END);
        label->SetFont(label->GetFont().Smaller());
        label->SetToolTip(id);
        itemSizer->Add(label, wxSizerFlags().Expand().Border(wxTOP, FromDIP(4)));
        itemSizer->AddStretchSpacer();
        item->SetSizer(itemSizer);
        sizer->Add(item, wxSizerFlags().Border(wxALL, FromDIP(2)));
    }
    m_gallery->FitInside();
    m_gallery->Layout();
}

WXSHOWCASE_PAGE(ArtProviderPage, core::category::kGraphics, 50, "wxArtProvider",
                "The stock icons for every art ID and client, at the sizes the platform "
                "suggests or any other, plus a custom provider adding an icon of the program.",
                "wxArtProvider", "wxBitmapBundle", "wxArtID", "wxArtClient");

}  // namespace
