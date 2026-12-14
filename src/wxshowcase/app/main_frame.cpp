#include "wxshowcase/app/main_frame.hpp"

#include "wxshowcase/app/app.hpp"
#include "wxshowcase/ui/demo_page.hpp"

#include <wx/aboutdlg.h>
#include <wx/artprov.h>
#include <wx/busyinfo.h>
#include <wx/config.h>
#include <wx/crt.h>
#include <wx/filedlg.h>
#include <wx/filename.h>
#include <wx/log.h>
#include <wx/menu.h>
#include <wx/msgdlg.h>
#include <wx/persist/toplevel.h>
#include <wx/platinfo.h>
#include <wx/settings.h>
#include <wx/simplebook.h>
#include <wx/srchctrl.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/toolbar.h>
#include <wx/treectrl.h>
#include <wx/utils.h>
#include <wx/wupdlock.h>

#include <algorithm>

namespace wxshowcase::app {

namespace {

enum {
    ID_Screenshot = wxID_HIGHEST + 1,
    ID_ViewNavigation,
    ID_ViewLog,
    ID_ClearLog,
    ID_FullScreen,
    ID_ResetLayout,
    ID_AppearanceSystem,
    ID_AppearanceLight,
    ID_AppearanceDark,
    ID_FindPage,
    ID_BuildInfo,
};

const char kLayoutKey[] = "/Layout/Perspective1";

class PageItemData : public wxTreeItemData {
public:
    explicit PageItemData(const core::PageInfo* info) : m_info(info) {}
    const core::PageInfo* GetInfo() const { return m_info; }

private:
    const core::PageInfo* m_info;
};

// Replaces everything that is awkward in a file name with dashes.
wxString Slug(const wxString& title)
{
    wxString slug;
    for (const wxUniChar ch : title.Lower()) {
        if (ch.IsAscii() && wxIsalnum(ch))
            slug += ch;
        else if (!slug.empty() && slug.Last() != '-')
            slug += '-';
    }
    while (slug.EndsWith("-"))
        slug.RemoveLast();
    return slug;
}

}  // namespace

MainFrame::MainFrame()
    : wxFrame(nullptr, wxID_ANY, wxTheApp->GetAppDisplayName(), wxDefaultPosition, wxDefaultSize,
              wxDEFAULT_FRAME_STYLE, "MainFrame"),
      m_tourTimer(this)
{
    wxIconBundle icons;
    const wxBitmapBundle logo =
        wxBitmapBundle::FromSVGFile(ui::DataPath("images/logo.svg"), wxSize(32, 32));
    if (logo.IsOk()) {
        for (const int size : {16, 24, 32, 48, 64, 128})
            icons.AddIcon(logo.GetIcon(wxSize(size, size)));
        SetIcons(icons);
    }

    CreateMenus();
    CreateTools();
    CreateStatusBar(3);
    const int widths[] = {-1, FromDIP(170), FromDIP(230)};
    SetStatusWidths(3, widths);
    SetStatusText(wxString::Format("%s, %s", wxVERSION_STRING,
                                   wxPlatformInfo::Get().GetPortIdName()),
                  2);

    CreatePanes();
    PopulateTree(wxString());

    Bind(wxEVT_CLOSE_WINDOW, &MainFrame::OnClose, this);
    Bind(wxEVT_TIMER, &MainFrame::OnTourTimer, this, m_tourTimer.GetId());

    // wxPersistenceManager saves the position, size and maximised state of
    // the window when it is destroyed and restores them here.
    if (!wxPersistentRegisterAndRestore(this)) {
        SetSize(FromDIP(wxSize(1180, 780)));
        Centre();
    }

    wxLogMessage("Welcome to %s. %zu pages show %zu wxWidgets classes.",
                 wxTheApp->GetAppDisplayName(), core::PageRegistry::Global().Count(),
                 core::PageRegistry::Global().Classes().size());
}

MainFrame::~MainFrame()
{
    // Destroy the pages first: some of them have work to stop or state to
    // restore (threads, timers, their own log targets).
    m_book->DeleteAllPages();
    // The log control is about to be destroyed: stop logging to it.
    delete wxLog::SetActiveTarget(m_previousLog);
    m_aui.UnInit();
}

void MainFrame::CreateMenus()
{
    auto* file = new wxMenu;
    file->Append(ID_Screenshot, "Save &Screenshot...\tCtrl+Shift+S",
                 "Save a picture of this window to a file");
    file->AppendSeparator();
    file->Append(wxID_EXIT);

    auto* appearance = new wxMenu;
    appearance->AppendRadioItem(ID_AppearanceSystem, "&System default");
    appearance->AppendRadioItem(ID_AppearanceLight, "&Light");
    appearance->AppendRadioItem(ID_AppearanceDark, "&Dark");
    const wxString current = wxGetApp().GetAppearanceName();
    appearance->Check(current == "light"  ? ID_AppearanceLight
                      : current == "dark" ? ID_AppearanceDark
                                          : ID_AppearanceSystem,
                      true);

    auto* view = new wxMenu;
    view->AppendCheckItem(ID_ViewNavigation, "&Navigation Pane\tCtrl+1");
    view->AppendCheckItem(ID_ViewLog, "&Log Pane\tCtrl+2");
    view->Append(ID_ClearLog, "&Clear Log\tCtrl+L");
    view->AppendSeparator();
    view->AppendSubMenu(appearance, "&Appearance");
    view->AppendCheckItem(ID_FullScreen, "&Full Screen\tF11");
    view->Append(ID_ResetLayout, "&Reset Layout");

    auto* go = new wxMenu;
    go->Append(wxID_BACKWARD, "&Previous Page\tCtrl+PgUp");
    go->Append(wxID_FORWARD, "&Next Page\tCtrl+PgDn");
    go->Append(wxID_HOME, "&First Page\tCtrl+Home");
    go->AppendSeparator();
    go->Append(ID_FindPage, "&Find Page...\tCtrl+K", "Search the pages by name or class");

    auto* help = new wxMenu;
    help->Append(ID_BuildInfo, "wxWidgets &Build Information");
    help->Append(wxID_ABOUT);

    auto* bar = new wxMenuBar;
    bar->Append(file, "&File");
    bar->Append(view, "&View");
    bar->Append(go, "&Go");
    bar->Append(help, "&Help");
    SetMenuBar(bar);

    Bind(wxEVT_MENU, [this](wxCommandEvent&) { Close(); }, wxID_EXIT);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { SaveScreenshot(); }, ID_Screenshot);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { Step(-1); }, wxID_BACKWARD);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { Step(+1); }, wxID_FORWARD);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { ShowFirstPage(); }, wxID_HOME);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { m_log->Clear(); }, ID_ClearLog);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { ResetLayout(); }, ID_ResetLayout);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { wxInfoMessageBox(this); }, ID_BuildInfo);
    Bind(wxEVT_MENU, &MainFrame::OnAbout, this, wxID_ABOUT);
    Bind(wxEVT_MENU, [this](wxCommandEvent& event) { ShowFullScreen(event.IsChecked()); },
         ID_FullScreen);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { ChooseAppearance("system"); },
         ID_AppearanceSystem);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { ChooseAppearance("light"); }, ID_AppearanceLight);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { ChooseAppearance("dark"); }, ID_AppearanceDark);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) {
        m_aui.GetPane("navigation").Show();
        m_aui.Update();
        m_search->SetFocus();
        m_search->SelectAll();
    }, ID_FindPage);

    // The pane items toggle the panes; wxUpdateUIEvent keeps their check
    // marks right however a pane was closed.
    const auto bindPane = [this](int id, const char* name) {
        Bind(wxEVT_MENU, [this, name](wxCommandEvent& event) {
            m_aui.GetPane(name).Show(event.IsChecked());
            m_aui.Update();
        }, id);
        Bind(wxEVT_UPDATE_UI, [this, name](wxUpdateUIEvent& event) {
            event.Check(m_aui.GetPane(name).IsShown());
        }, id);
    };
    bindPane(ID_ViewNavigation, "navigation");
    bindPane(ID_ViewLog, "log");
}

void MainFrame::CreateTools()
{
    wxToolBar* tools = CreateToolBar(wxTB_HORIZONTAL | wxTB_FLAT);
    const auto art = [](const wxArtID& id) {
        return wxArtProvider::GetBitmapBundle(id, wxART_TOOLBAR);
    };
    tools->AddTool(wxID_HOME, "First", art(wxART_GO_HOME), "First page");
    tools->AddTool(wxID_BACKWARD, "Previous", art(wxART_GO_BACK), "Previous page");
    tools->AddTool(wxID_FORWARD, "Next", art(wxART_GO_FORWARD), "Next page");
    tools->AddSeparator();
    tools->AddTool(ID_FindPage, "Find", art(wxART_FIND), "Find a page");
    tools->AddTool(ID_Screenshot, "Screenshot", art(wxART_FILE_SAVE_AS), "Save a screenshot");
    tools->AddSeparator();
    tools->AddTool(wxID_ABOUT, "About", art(wxART_INFORMATION), "About this program");
    tools->Realize();
}

void MainFrame::CreatePanes()
{
    m_aui.SetManagedWindow(this);

    // Navigation: search box above the tree.
    auto* navigation = new wxPanel(this);
    m_search = new wxSearchCtrl(navigation, wxID_ANY);
    m_search->SetDescriptiveText("Search pages and classes");
    m_search->ShowCancelButton(true);
    m_tree = new wxTreeCtrl(navigation, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                            wxTR_DEFAULT_STYLE | wxTR_HIDE_ROOT | wxTR_SINGLE |
                                wxTR_FULL_ROW_HIGHLIGHT | wxBORDER_NONE);
    auto* navigationSizer = new wxBoxSizer(wxVERTICAL);
    navigationSizer->Add(m_search, wxSizerFlags().Expand().Border(wxALL, FromDIP(4)));
    navigationSizer->Add(m_tree, wxSizerFlags(1).Expand());
    navigation->SetSizer(navigationSizer);

    m_search->Bind(wxEVT_TEXT, [this](wxCommandEvent&) { PopulateTree(m_search->GetValue()); });
    m_search->Bind(wxEVT_SEARCH_CANCEL, [this](wxCommandEvent&) { m_search->Clear(); });
    m_tree->Bind(wxEVT_TREE_SEL_CHANGED, &MainFrame::OnTreeSelection, this);

    // Content: a header describing the page above the page itself.
    auto* content = new wxPanel(this);
    m_title = new wxStaticText(content, wxID_ANY, wxString());
    m_title->SetFont(GetFont().Bold().Scaled(1.5f));
    m_summary = new wxStaticText(content, wxID_ANY, wxString());
    m_classes = new wxStaticText(content, wxID_ANY, wxString(), wxDefaultPosition, wxDefaultSize,
                                 wxST_ELLIPSIZE_END);
    m_classes->SetFont(ui::MonospaceFont().Smaller());
    m_classes->SetForegroundColour(wxSystemSettings::GetColour(wxSYS_COLOUR_GRAYTEXT));
    m_book = new wxSimplebook(content, wxID_ANY);

    auto* contentSizer = new wxBoxSizer(wxVERTICAL);
    const int gap = FromDIP(8);
    contentSizer->Add(m_title, wxSizerFlags().Expand().Border(wxLEFT | wxRIGHT | wxTOP, gap));
    contentSizer->Add(m_summary, wxSizerFlags().Expand().Border(wxLEFT | wxRIGHT | wxTOP, gap));
    contentSizer->Add(m_classes, wxSizerFlags().Expand().Border(wxALL, gap));
    contentSizer->Add(m_book, wxSizerFlags(1).Expand());
    content->SetSizer(contentSizer);
    content->Bind(wxEVT_SIZE, [this](wxSizeEvent& event) {
        event.Skip();
        WrapSummary();
    });

    // Log: all wxLogXXX() calls of the program end up in this control.
    m_log = new wxTextCtrl(this, wxID_ANY, wxString(), wxDefaultPosition, wxDefaultSize,
                           wxTE_MULTILINE | wxTE_READONLY | wxTE_RICH2 | wxBORDER_NONE);
    m_log->SetFont(ui::MonospaceFont());
    m_previousLog = wxLog::SetActiveTarget(new wxLogTextCtrl(m_log));

    m_aui.AddPane(navigation, wxAuiPaneInfo()
                                  .Name("navigation")
                                  .Caption("Pages")
                                  .Left()
                                  .BestSize(FromDIP(wxSize(250, 400)))
                                  .MinSize(FromDIP(wxSize(150, 100))));
    m_aui.AddPane(content, wxAuiPaneInfo().Name("content").CentrePane());
    m_aui.AddPane(m_log, wxAuiPaneInfo()
                             .Name("log")
                             .Caption("Log")
                             .Bottom()
                             .BestSize(FromDIP(wxSize(400, 130)))
                             .MinSize(FromDIP(wxSize(100, 50))));

    m_defaultLayout = m_aui.SavePerspective();
    const wxString saved = wxConfigBase::Get()->Read(kLayoutKey, wxString());
    if (!saved.empty())
        m_aui.LoadPerspective(saved, false);
    m_aui.Update();
}

void MainFrame::PopulateTree(const wxString& filter)
{
    const wxWindowUpdateLocker noUpdates(m_tree);

    // Rebuilding the tree must not switch pages.
    m_tree->Unbind(wxEVT_TREE_SEL_CHANGED, &MainFrame::OnTreeSelection, this);
    m_tree->DeleteAllItems();
    m_treeItems.clear();

    const wxTreeItemId root = m_tree->AddRoot("Pages");
    wxTreeItemId categoryItem;
    wxString category;
    const auto pages = core::PageRegistry::Global().Filter(filter);
    for (const core::PageInfo* page : pages) {
        if (!categoryItem.IsOk() || page->category != category) {
            category = page->category;
            categoryItem = m_tree->AppendItem(root, category);
            m_tree->SetItemBold(categoryItem);
        }
        m_treeItems[page] = m_tree->AppendItem(categoryItem, page->title, -1, -1,
                                               new PageItemData(page));
    }
    m_tree->ExpandAll();

    const auto current = m_treeItems.find(m_current);
    if (current != m_treeItems.end()) {
        m_tree->SelectItem(current->second);
        m_tree->EnsureVisible(current->second);
    } else if (!pages.empty()) {
        wxTreeItemIdValue cookie;
        m_tree->ScrollTo(m_tree->GetFirstChild(root, cookie));
    }
    m_tree->Bind(wxEVT_TREE_SEL_CHANGED, &MainFrame::OnTreeSelection, this);

    SetStatusText(filter.empty()
                      ? wxString::Format("%zu pages", pages.size())
                      : wxString::Format("%zu of %zu pages", pages.size(),
                                         core::PageRegistry::Global().Count()),
                  1);
}

void MainFrame::OnTreeSelection(wxTreeEvent& event)
{
    const wxTreeItemId item = event.GetItem();
    if (!item.IsOk())
        return;
    if (const auto* data = dynamic_cast<PageItemData*>(m_tree->GetItemData(item)))
        Display(data->GetInfo());
}

void MainFrame::SelectInTree(const core::PageInfo* info)
{
    if (m_treeItems.find(info) == m_treeItems.end()) {
        // Hidden by the current search: drop the filter.
        m_search->ChangeValue(wxString());
        PopulateTree(wxString());
    }
    const auto item = m_treeItems.find(info);
    if (item == m_treeItems.end())
        return;
    m_tree->SelectItem(item->second);  // ends up in Display() via the event
    m_tree->EnsureVisible(item->second);
    if (m_current != info)
        Display(info);
}

void MainFrame::Display(const core::PageInfo* info)
{
    if (!info || info == m_current)
        return;

    auto page = m_bookPages.find(info);
    if (page == m_bookPages.end()) {
        // Pages are only created when first shown, which keeps start-up fast.
        const wxBusyCursor busy;
        const wxWindowUpdateLocker noUpdates(m_book);
        wxWindow* window = info->create(m_book);
        m_book->AddPage(window, info->title);
        page = m_bookPages.emplace(info, m_book->GetPageCount() - 1).first;
    }
    m_book->ChangeSelection(page->second);
    m_current = info;

    m_title->SetLabel(info->title);
    m_summaryWidth = -1;
    WrapSummary();
    wxString classes;
    for (const wxString& name : info->classes)
        classes += (classes.empty() ? "" : "  ") + name;
    m_classes->SetLabel(classes);
    m_classes->SetToolTip(classes);
    m_title->GetParent()->Layout();

    SetTitle(wxString::Format("%s - %s", info->title, wxTheApp->GetAppDisplayName()));
    SetStatusText(info->category, 0);
    wxConfigBase::Get()->Write("/LastPage", info->title);
}

void MainFrame::WrapSummary()
{
    // wxStaticText does not wrap by itself: the line breaks are recomputed
    // whenever the width available to the summary changes.
    wxWindow* content = m_summary->GetParent();
    const int width = content->GetClientSize().x - 2 * FromDIP(8);
    if (!m_current || width <= 0 || width == m_summaryWidth)
        return;
    m_summaryWidth = width;
    m_summary->SetLabel(m_current->summary);
    m_summary->Wrap(width);
    content->Layout();
}

bool MainFrame::ShowPage(const wxString& title)
{
    const core::PageInfo* info = core::PageRegistry::Global().Find(title);
    if (!info)
        return false;
    SelectInTree(info);
    return true;
}

void MainFrame::ShowFirstPage()
{
    const auto pages = core::PageRegistry::Global().All();
    if (!pages.empty())
        SelectInTree(pages.front());
}

void MainFrame::Step(int delta)
{
    const auto pages = core::PageRegistry::Global().All();
    if (pages.empty())
        return;
    const auto current = std::find(pages.begin(), pages.end(), m_current);
    const auto count = static_cast<long>(pages.size());
    long index = current == pages.end() ? 0 : static_cast<long>(current - pages.begin()) + delta;
    index = (index % count + count) % count;
    SelectInTree(pages[static_cast<size_t>(index)]);
}

void MainFrame::SaveScreenshot()
{
    // Take the picture before the dialog covers the window.
    Update();
    const wxBitmap bitmap = ui::CaptureWindow(this);
    if (!bitmap.IsOk()) {
        wxMessageBox("wxWidgets cannot capture the screen reliably on this platform; please "
                     "use the screenshot tool of the desktop instead.",
                     "Save Screenshot", wxOK | wxICON_INFORMATION, this);
        return;
    }

    wxFileDialog dialog(this, "Save screenshot", wxString(),
                        (m_current ? Slug(m_current->title) : wxString("wxshowcase")) + ".png",
                        "PNG images (*.png)|*.png|JPEG images (*.jpg)|*.jpg",
                        wxFD_SAVE | wxFD_OVERWRITE_PROMPT);
    if (dialog.ShowModal() != wxID_OK)
        return;
    if (bitmap.ConvertToImage().SaveFile(dialog.GetPath()))
        wxLogMessage("Screenshot saved to %s", dialog.GetPath());
}

void MainFrame::ChooseAppearance(const wxString& name)
{
    wxConfigBase::Get()->Write("/Appearance", name);
    if (name != wxGetApp().GetAppearanceName()) {
        wxMessageBox("wxApp::SetAppearance() has to be called before the first window is "
                     "created, so the new appearance is used the next time the program starts.",
                     "Appearance", wxOK | wxICON_INFORMATION, this);
    }
}

void MainFrame::ResetLayout()
{
    m_aui.LoadPerspective(m_defaultLayout);
    wxLogMessage("Pane layout reset.");
}

void MainFrame::StartTour(const wxString& directory)
{
    m_tourPages = core::PageRegistry::Global().All();
    m_tourIndex = 0;
    if (m_tourPages.empty())
        return;

    m_tourDir = directory;
    if (ui::CanCaptureWindows()) {
        if (!wxFileName::Mkdir(directory, wxS_DIR_DEFAULT, wxPATH_MKDIR_FULL)) {
            wxLogError("Cannot create the directory \"%s\".", directory);
            m_tourDir.clear();
        }
    } else {
        wxFprintf(stderr, "Screenshots cannot be taken by the program on this platform: "
                          "the pages are only visited.\n");
        m_tourDir.clear();
    }

    ResetLayout();
    SetSize(FromDIP(wxSize(1280, 860)));
    SelectInTree(m_tourPages.front());
    m_tourShown = false;
    m_tourTimer.StartOnce(1500);
}

void MainFrame::OnTourTimer(wxTimerEvent&)
{
    // The tour alternates between two steps: a page that has had time to
    // paint itself is announced (and captured), then the next one is shown.
    if (!m_tourShown) {
        const core::PageInfo* info = m_tourPages[m_tourIndex];
        // One line per page on the standard output lets scripts follow the
        // tour, for instance to take the screenshots with an external tool.
        wxPrintf("page %zu/%zu: %s\n", m_tourIndex + 1, m_tourPages.size(), info->title);
        fflush(stdout);

        if (!m_tourDir.empty()) {
            const wxString file = wxString::Format("%s%c%02zu-%s.png", m_tourDir,
                                                   wxFILE_SEP_PATH, m_tourIndex + 1,
                                                   Slug(info->title));
            const wxBitmap bitmap = ui::CaptureWindow(this);
            if (!bitmap.IsOk() || !bitmap.ConvertToImage().SaveFile(file, wxBITMAP_TYPE_PNG))
                wxLogError("Could not save %s", file);
        }
        m_tourShown = true;
        m_tourTimer.StartOnce(700);
        return;
    }

    if (++m_tourIndex == m_tourPages.size()) {
        Close(true);
        return;
    }
    SelectInTree(m_tourPages[m_tourIndex]);
    m_tourShown = false;
    m_tourTimer.StartOnce(900);
}

void MainFrame::OnClose(wxCloseEvent& event)
{
    m_tourTimer.Stop();
    if (!IsFullScreen())
        wxConfigBase::Get()->Write(kLayoutKey, m_aui.SavePerspective());
    wxConfigBase::Get()->Flush();
    event.Skip();  // let the default handler destroy the frame
}

void MainFrame::OnAbout(wxCommandEvent&)
{
    wxAboutDialogInfo info;
    info.SetName(wxTheApp->GetAppDisplayName());
    info.SetVersion(WXSHOWCASE_VERSION);
    info.SetDescription(wxString::Format(
        "A tour of the wxWidgets library: %zu pages demonstrating %zu classes.\n\n"
        "Built with %s.\nRunning on %s.",
        core::PageRegistry::Global().Count(), core::PageRegistry::Global().Classes().size(),
        wxGetLibraryVersionInfo().GetVersionString(), wxGetOsDescription()));
    info.SetWebSite("https://www.wxwidgets.org", "wxWidgets home page");
    info.SetCopyright("Sample code, free to use for any purpose.");
    wxAboutBox(info, this);
}

}  // namespace wxshowcase::app
