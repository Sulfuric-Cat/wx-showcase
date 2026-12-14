#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/artprov.h>
#include <wx/aui/aui.h>
#include <wx/choice.h>
#include <wx/log.h>
#include <wx/menu.h>
#include <wx/treectrl.h>

namespace {

using namespace wxshowcase;

enum {
    ID_SaveLayout = wxID_HIGHEST + 100,
    ID_RestoreLayout,
    ID_DefaultLayout,
    ID_NewTab,
    ID_FloatOutput,
    ID_ShowAll,
    ID_Options,
};

// wxAuiManager lays out any window, not just frames: here the page itself.
// (The main window of this program is managed by another wxAuiManager.)
class AuiPage : public wxPanel {
public:
    explicit AuiPage(wxWindow* parent);
    ~AuiPage() override { m_aui.UnInit(); }

private:
    wxAuiToolBar* NewToolBar();
    wxAuiNotebook* NewNotebook();
    wxTextCtrl* NewEditor(wxWindow* parent, const wxString& text);

    wxAuiManager m_aui;
    wxAuiNotebook* m_notebook = nullptr;
    wxString m_defaultLayout;
    wxString m_savedLayout;
    int m_tabCounter = 3;
};

AuiPage::AuiPage(wxWindow* parent) : wxPanel(parent)
{
    m_aui.SetManagedWindow(this);
    m_aui.SetFlags(wxAUI_MGR_DEFAULT | wxAUI_MGR_ALLOW_ACTIVE_PANE | wxAUI_MGR_LIVE_RESIZE);

    auto* tree = new wxTreeCtrl(this, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                wxTR_DEFAULT_STYLE | wxBORDER_NONE);
    const wxTreeItemId root = tree->AddRoot("Workspace");
    for (const char* name : {"Sources", "Headers", "Resources"}) {
        const wxTreeItemId folder = tree->AppendItem(root, name);
        tree->AppendItem(folder, wxString(name).Lower() + " item 1");
        tree->AppendItem(folder, wxString(name).Lower() + " item 2");
    }
    tree->ExpandAll();

    auto* output = new wxTextCtrl(this, wxID_ANY,
                                  "A pane docked at the bottom.\nDrag its caption to dock it "
                                  "elsewhere or to make it float.",
                                  wxDefaultPosition, wxDefaultSize,
                                  wxTE_MULTILINE | wxTE_READONLY | wxBORDER_NONE);
    auto* properties = new wxTextCtrl(this, wxID_ANY,
                                      "A pane with maximise,\npin and close buttons.",
                                      wxDefaultPosition, wxDefaultSize,
                                      wxTE_MULTILINE | wxTE_READONLY | wxBORDER_NONE);
    m_notebook = NewNotebook();

    // wxAuiPaneInfo describes where a pane goes and what it can do.
    m_aui.AddPane(NewToolBar(), wxAuiPaneInfo().Name("toolbar").ToolbarPane().Top().Gripper());
    m_aui.AddPane(tree, wxAuiPaneInfo()
                            .Name("workspace")
                            .Caption("Workspace")
                            .Left()
                            .BestSize(FromDIP(wxSize(180, 200)))
                            .MinSize(FromDIP(wxSize(100, 80))));
    m_aui.AddPane(output, wxAuiPaneInfo()
                              .Name("output")
                              .Caption("Output")
                              .Bottom()
                              .BestSize(FromDIP(wxSize(300, 90)))
                              .FloatingSize(FromDIP(wxSize(320, 160))));
    m_aui.AddPane(properties, wxAuiPaneInfo()
                                  .Name("properties")
                                  .Caption("Properties")
                                  .Right()
                                  .BestSize(FromDIP(wxSize(170, 200)))
                                  .MaximizeButton()
                                  .PinButton());
    m_aui.AddPane(m_notebook, wxAuiPaneInfo().Name("documents").CentrePane().PaneBorder(false));
    m_aui.Update();
    m_defaultLayout = m_savedLayout = m_aui.SavePerspective();

    // The whole layout fits in a string, e.g. to keep it between sessions.
    Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
        m_savedLayout = m_aui.SavePerspective();
        wxLogMessage("Layout saved (%zu characters): %s...", m_savedLayout.length(),
                     m_savedLayout.Left(70));
    }, ID_SaveLayout);
    Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
        m_aui.LoadPerspective(m_savedLayout);
        wxLogMessage("Saved layout restored");
    }, ID_RestoreLayout);
    Bind(wxEVT_TOOL, [this](wxCommandEvent&) { m_aui.LoadPerspective(m_defaultLayout); },
         ID_DefaultLayout);
    Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
        const wxString title = wxString::Format("Document %d", ++m_tabCounter);
        m_notebook->AddPage(NewEditor(m_notebook, title + "\n\nA new tab."), title, true,
                            wxArtProvider::GetBitmapBundle(wxART_NORMAL_FILE, wxART_MENU));
    }, ID_NewTab);
    Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
        wxAuiPaneInfo& pane = m_aui.GetPane("output");
        if (pane.IsFloating())
            pane.Dock();
        else
            pane.Float().FloatingPosition(ClientToScreen(FromDIP(wxPoint(120, 120))));
        pane.Show();
        m_aui.Update();
    }, ID_FloatOutput);
    Bind(wxEVT_TOOL, [this](wxCommandEvent&) {
        for (wxAuiPaneInfo& pane : m_aui.GetAllPanes())
            pane.Show();
        m_aui.Update();
    }, ID_ShowAll);
    // A tool with a drop-down arrow shows a menu below itself.
    Bind(wxEVT_AUITOOLBAR_TOOL_DROPDOWN, [this](wxAuiToolBarEvent& event) {
        if (!event.IsDropDownClicked()) {
            event.Skip();
            return;
        }
        auto* toolbar = wxStaticCast(event.GetEventObject(), wxAuiToolBar);
        wxMenu menu;
        menu.AppendCheckItem(wxID_ANY, "Transparent drag")
            ->Check((m_aui.GetFlags() & wxAUI_MGR_TRANSPARENT_DRAG) != 0);
        const int id = menu.FindItemByPosition(0)->GetId();
        const wxRect rect = toolbar->GetToolRect(event.GetId());
        toolbar->SetToolSticky(event.GetId(), true);
        if (toolbar->GetPopupMenuSelectionFromUser(menu, rect.GetBottomLeft()) == id)
            m_aui.SetFlags(m_aui.GetFlags() ^ wxAUI_MGR_TRANSPARENT_DRAG);
        toolbar->SetToolSticky(event.GetId(), false);
    }, ID_Options);

    Bind(wxEVT_AUI_PANE_CLOSE, [](wxAuiManagerEvent& event) {
        wxLogMessage("wxEVT_AUI_PANE_CLOSE: \"%s\" (\"Show all panes\" brings it back)",
                     event.GetPane()->caption);
    });
    Bind(wxEVT_AUI_PANE_MAXIMIZE, [](wxAuiManagerEvent& event) {
        wxLogMessage("wxEVT_AUI_PANE_MAXIMIZE: \"%s\"", event.GetPane()->caption);
    });
}

wxAuiToolBar* AuiPage::NewToolBar()
{
    auto* toolbar = new wxAuiToolBar(this, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                     wxAUI_TB_DEFAULT_STYLE | wxAUI_TB_OVERFLOW |
                                         wxAUI_TB_HORZ_TEXT | wxAUI_TB_PLAIN_BACKGROUND);
    const auto art = [](const char* id) { return wxArtProvider::GetBitmapBundle(id, wxART_MENU); };
    toolbar->AddTool(ID_NewTab, "New tab", art(wxART_NEW), "Add a tab to the notebook");
    toolbar->AddSeparator();
    toolbar->AddTool(ID_SaveLayout, "Save layout", art(wxART_FILE_SAVE),
                     "Remember the current arrangement of the panes");
    toolbar->AddTool(ID_RestoreLayout, "Restore", art(wxART_UNDO), "Go back to the saved layout");
    toolbar->AddTool(ID_DefaultLayout, "Default", art(wxART_GO_HOME), "The initial layout");
    toolbar->AddSeparator();
    toolbar->AddTool(ID_FloatOutput, "Float/dock output", art(wxART_FULL_SCREEN),
                     "Make the output pane a floating window, or dock it again");
    toolbar->AddTool(ID_ShowAll, "Show all panes", art(wxART_LIST_VIEW),
                     "Show the panes that were closed");
    toolbar->AddTool(ID_Options, "Options", art(wxART_HELP_SETTINGS));
    toolbar->SetToolDropDown(ID_Options, true);
    toolbar->Realize();
    return toolbar;
}

wxAuiNotebook* AuiPage::NewNotebook()
{
    // Tabs can be reordered, dragged to split the notebook, closed and - new
    // in 3.3 - pinned with the button on the active tab.
    auto* notebook = new wxAuiNotebook(this, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                       wxAUI_NB_TOP | wxAUI_NB_TAB_MOVE | wxAUI_NB_TAB_SPLIT |
                                           wxAUI_NB_SCROLL_BUTTONS | wxAUI_NB_WINDOWLIST_BUTTON |
                                           wxAUI_NB_CLOSE_ON_ALL_TABS |
                                           wxAUI_NB_MIDDLE_CLICK_CLOSE |
                                           wxAUI_NB_PIN_ON_ACTIVE_TAB |
                                           wxAUI_NB_UNPIN_ON_ALL_PINNED | wxBORDER_NONE);
    const wxBitmapBundle icon = wxArtProvider::GetBitmapBundle(wxART_NORMAL_FILE, wxART_MENU);
    notebook->AddPage(NewEditor(notebook,
                                "wxAuiNotebook\n\n"
                                "- drag a tab to reorder it, or to an edge of the notebook to "
                                "split it;\n"
                                "- this tab is locked: it can be neither closed nor moved;\n"
                                "- the next one is pinned: it stays at the left, unpin it with "
                                "the button on the tab;\n"
                                "- the button at the right end lists all the tabs."),
                      "Read me", true, icon);
    notebook->AddPage(NewEditor(notebook, "A pinned tab."), "Pinned", false, icon);
    notebook->AddPage(NewEditor(notebook, "An ordinary tab: close it with its button or with "
                                          "the middle mouse button."),
                      "Document 3", false, icon);
    notebook->SetPageKind(0, wxAuiTabKind::Locked);
    notebook->SetPageKind(1, wxAuiTabKind::Pinned);
    notebook->SetPageToolTip(2, "Each tab can have its own tooltip");

    notebook->Bind(wxEVT_AUINOTEBOOK_PAGE_CLOSE, [notebook](wxAuiNotebookEvent& event) {
        const wxString title = notebook->GetPageText(static_cast<size_t>(event.GetSelection()));
        if (notebook->GetPageCount() <= 2) {
            wxLogMessage("wxEVT_AUINOTEBOOK_PAGE_CLOSE: vetoed, \"%s\" is the last document",
                         title);
            event.Veto();
        } else {
            wxLogMessage("wxEVT_AUINOTEBOOK_PAGE_CLOSE: \"%s\"", title);
        }
    });
    notebook->Bind(wxEVT_AUINOTEBOOK_PAGE_CHANGED, [notebook](wxAuiNotebookEvent& event) {
        wxLogMessage("wxEVT_AUINOTEBOOK_PAGE_CHANGED: \"%s\"",
                     notebook->GetPageText(static_cast<size_t>(event.GetSelection())));
    });
    notebook->Bind(wxEVT_AUINOTEBOOK_END_DRAG,
                   [](wxAuiNotebookEvent&) { wxLogMessage("wxEVT_AUINOTEBOOK_END_DRAG"); });
    return notebook;
}

wxTextCtrl* AuiPage::NewEditor(wxWindow* parent, const wxString& text)
{
    return new wxTextCtrl(parent, wxID_ANY, text, wxDefaultPosition, wxDefaultSize,
                          wxTE_MULTILINE | wxBORDER_NONE);
}

WXSHOWCASE_PAGE(AuiPage, core::category::kFrameworks, 10, "wxAUI docking",
                "The Advanced User Interface library: dockable and floating panes, a toolbar "
                "with overflow and drop-down, perspectives, and a notebook with movable, "
                "splittable, pinned and locked tabs.",
                "wxAuiManager", "wxAuiPaneInfo", "wxAuiToolBar", "wxAuiNotebook",
                "wxAuiNotebookEvent", "wxAuiManagerEvent", "wxAuiTabKind");

}  // namespace
