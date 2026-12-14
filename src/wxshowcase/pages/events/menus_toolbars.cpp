#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/artprov.h>
#include <wx/choice.h>
#include <wx/filehistory.h>
#include <wx/frame.h>
#include <wx/gauge.h>
#include <wx/log.h>
#include <wx/menu.h>
#include <wx/srchctrl.h>
#include <wx/statusbr.h>
#include <wx/timer.h>
#include <wx/toolbar.h>

namespace {

using namespace wxshowcase;

enum {
    ID_Modify = wxID_HIGHEST + 500,
    ID_ToolbarText,
    ID_StatusBar,
    ID_IconsSmall,
    ID_IconsLarge,
    ID_AddItem,
    ID_RemoveItem,
    ID_AddMenu,
    ID_AlignLeft,
    ID_AlignCentre,
    ID_AlignRight,
    ID_Colour,
    ID_ColourRed,
    ID_ColourGreen,
    ID_ColourBlue,
    ID_FirstDynamic,
};

// A frame showing what menu bars, toolbars and status bars can do.
class BarsFrame : public wxFrame {
public:
    explicit BarsFrame(wxWindow* parent);

private:
    void CreateMenus();
    void RecreateToolBar();
    void CreateStatus();
    void PlaceGauge();

    wxMenu* m_dynamicMenu = nullptr;
    wxFileHistory m_history{4};
    wxGauge* m_gauge = nullptr;
    wxTimer m_clock;
    int m_dynamicCount = 0;
    bool m_modified = false;
    bool m_toolbarText = true;
    bool m_largeIcons = false;
};

BarsFrame::BarsFrame(wxWindow* parent)
    : wxFrame(parent, wxID_ANY, "Menus, toolbars and the status bar", wxDefaultPosition,
              wxDefaultSize, wxDEFAULT_FRAME_STYLE | wxFRAME_FLOAT_ON_PARENT),
      m_clock(this)
{
    SetSize(FromDIP(wxSize(720, 420)));
    CreateMenus();
    RecreateToolBar();
    CreateStatus();

    auto* panel = new wxPanel(this);
    auto* sizer = new wxBoxSizer(wxVERTICAL);
    sizer->Add(new wxStaticText(panel, wxID_ANY,
                                "Things to try:\n\n"
                                "  - move over menu items and tools: their help text is shown in "
                                "the status bar;\n"
                                "  - File > Mark as Modified enables Save, in the menu and the "
                                "toolbar at once;\n"
                                "  - the View menu changes the toolbar; the Dynamic menu changes "
                                "itself;\n"
                                "  - right-click here for a context menu;\n"
                                "  - the arrow next to the palette tool opens a drop-down menu."),
               wxSizerFlags().DoubleBorder());
    panel->SetSizer(sizer);

    panel->Bind(wxEVT_CONTEXT_MENU, [panel](wxContextMenuEvent&) {
        wxMenu menu("Context menu");  // a title, shown by some platforms
        menu.Append(wxID_COPY);
        menu.Append(wxID_PASTE);
        menu.AppendSeparator();
        menu.Append(wxID_PROPERTIES);
        // The selection arrives as an ordinary wxEVT_MENU in this frame.
        panel->PopupMenu(&menu);
    });

    // One handler logs every command of the frame not handled elsewhere.
    Bind(wxEVT_MENU, [this](wxCommandEvent& event) {
        const int id = event.GetId();
        if (id >= wxID_FILE1 && id <= wxID_FILE9) {
            wxLogMessage("Recent file chosen: %s",
                         m_history.GetHistoryFile(static_cast<size_t>(id - wxID_FILE1)));
            return;
        }
        const wxMenuItem* item = GetMenuBar()->FindItem(id);
        wxLogMessage("wxEVT_MENU: %s%s", item ? item->GetItemLabelText()
                                              : wxString::Format("command %d", id),
                     event.IsChecked() ? " (checked)" : "");
    });
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { Close(); }, wxID_EXIT);
    Bind(wxEVT_MENU_OPEN, [this](wxMenuEvent& event) {
        if (event.GetMenu() == m_dynamicMenu)
            wxLogMessage("wxEVT_MENU_OPEN: the Dynamic menu, with %d extra item(s)",
                         m_dynamicCount);
        event.Skip();
    });
}

void BarsFrame::CreateMenus()
{
    const auto withBitmap = [](wxMenu* menu, int id, const char* art, const wxString& text = {},
                               const wxString& help = {}) {
        wxMenuItem* item = new wxMenuItem(menu, id, text, help);
        item->SetBitmap(wxArtProvider::GetBitmapBundle(art, wxART_MENU));
        return menu->Append(item);
    };

    // --- File: stock items, a submenu with the recent files -----------------
    auto* file = new wxMenu;
    withBitmap(file, wxID_NEW, wxART_NEW);
    withBitmap(file, wxID_OPEN, wxART_FILE_OPEN);
    auto* recent = new wxMenu;
    file->AppendSubMenu(recent, "Open &Recent");
    // wxFileHistory maintains the numbered items of a menu.
    m_history.UseMenu(recent);
    for (const char* name : {"notes.txt", "report-2026.txt", "todo.txt"})
        m_history.AddFileToHistory(name);
    withBitmap(file, wxID_SAVE, wxART_FILE_SAVE);
    file->AppendSeparator();
    file->AppendCheckItem(ID_Modify, "&Mark as Modified\tCtrl+M",
                          "Pretend that the document was changed");
    file->AppendSeparator();
    file->Append(wxID_EXIT, "&Close\tCtrl+W", "Close this window");

    // --- Edit ---------------------------------------------------------------
    auto* edit = new wxMenu;
    withBitmap(edit, wxID_UNDO, wxART_UNDO);
    withBitmap(edit, wxID_REDO, wxART_REDO);
    edit->AppendSeparator();
    withBitmap(edit, wxID_CUT, wxART_CUT);
    withBitmap(edit, wxID_COPY, wxART_COPY);
    withBitmap(edit, wxID_PASTE, wxART_PASTE);

    // --- View: check and radio items ---------------------------------------
    auto* view = new wxMenu;
    view->AppendCheckItem(ID_ToolbarText, "Toolbar &Labels", "Show text below the tools")
        ->Check(m_toolbarText);
    view->AppendCheckItem(ID_StatusBar, "&Status Bar", "Show or hide the status bar")->Check();
    view->AppendSeparator();
    view->AppendRadioItem(ID_IconsSmall, "S&mall Icons", "16 pixel toolbar icons");
    view->AppendRadioItem(ID_IconsLarge, "L&arge Icons", "32 pixel toolbar icons");

    // --- Dynamic: a menu that changes at run time ---------------------------
    m_dynamicMenu = new wxMenu;
    m_dynamicMenu->Append(ID_AddItem, "&Add an Item\tCtrl+I");
    m_dynamicMenu->Append(ID_RemoveItem, "&Remove the Last Item");
    m_dynamicMenu->AppendCheckItem(ID_AddMenu, "Show an E&xtra Menu in the Bar");
    m_dynamicMenu->AppendSeparator();

    auto* bar = new wxMenuBar;
    bar->Append(file, "&File");
    bar->Append(edit, "&Edit");
    bar->Append(view, "&View");
    bar->Append(m_dynamicMenu, "&Dynamic");
    SetMenuBar(bar);

    Bind(wxEVT_MENU, [this](wxCommandEvent& event) { m_modified = event.IsChecked(); },
         ID_Modify);
    // Enabled state computed on demand: it applies to the menu item and to
    // the tool with the same ID.
    Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& event) { event.Enable(m_modified); },
         wxID_SAVE);
    Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& event) { event.Enable(m_dynamicCount > 0); },
         ID_RemoveItem);

    Bind(wxEVT_MENU, [this](wxCommandEvent& event) {
        m_toolbarText = event.IsChecked();
        RecreateToolBar();
    }, ID_ToolbarText);
    Bind(wxEVT_MENU, [this](wxCommandEvent& event) {
        GetStatusBar()->Show(event.IsChecked());
        SendSizeEvent();
    }, ID_StatusBar);
    const auto setIconSize = [this](wxCommandEvent& event) {
        m_largeIcons = event.GetId() == ID_IconsLarge;
        RecreateToolBar();
    };
    Bind(wxEVT_MENU, setIconSize, ID_IconsSmall);
    Bind(wxEVT_MENU, setIconSize, ID_IconsLarge);

    Bind(wxEVT_MENU, [this](wxCommandEvent&) {
        ++m_dynamicCount;
        m_dynamicMenu->Append(ID_FirstDynamic + m_dynamicCount,
                              wxString::Format("Item %d added at run time", m_dynamicCount));
    }, ID_AddItem);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) {
        m_dynamicMenu->Destroy(ID_FirstDynamic + m_dynamicCount);
        --m_dynamicCount;
    }, ID_RemoveItem);
    Bind(wxEVT_MENU, [this](wxCommandEvent& event) {
        wxMenuBar* menuBar = GetMenuBar();
        if (event.IsChecked()) {
            auto* extra = new wxMenu;
            extra->Append(wxID_ANY, "Nothing to see here");
            menuBar->Append(extra, "E&xtra");
        } else {
            delete menuBar->Remove(menuBar->GetMenuCount() - 1);
        }
    }, ID_AddMenu);
}

void BarsFrame::RecreateToolBar()
{
    // Changing the style is done by building a new toolbar.
    delete GetToolBar();
    SetToolBar(nullptr);

    long style = wxTB_HORIZONTAL | wxTB_FLAT;
    if (m_toolbarText)
        style |= wxTB_TEXT;
    wxToolBar* tools = CreateToolBar(style);
    const wxSize iconSize = m_largeIcons ? wxSize(32, 32) : wxSize(16, 16);
    const auto art = [iconSize](const char* id) {
        return wxArtProvider::GetBitmapBundle(id, wxART_TOOLBAR, iconSize);
    };

    tools->AddTool(wxID_NEW, "New", art(wxART_NEW), "Create a new document");
    tools->AddTool(wxID_OPEN, "Open", art(wxART_FILE_OPEN), "Open a document");
    tools->AddTool(wxID_SAVE, "Save", art(wxART_FILE_SAVE), "Save (enabled when modified)");
    tools->AddSeparator();
    // Radio tools: one of the group is down.
    tools->AddRadioTool(ID_AlignLeft, "Left", art(wxART_GO_BACK), wxBitmapBundle(),
                        "Align left");
    tools->AddRadioTool(ID_AlignCentre, "Centre", art(wxART_MINUS), wxBitmapBundle(), "Centre");
    tools->AddRadioTool(ID_AlignRight, "Right", art(wxART_GO_FORWARD), wxBitmapBundle(),
                        "Align right");
    tools->AddSeparator();
    // A check tool stays down until clicked again.
    tools->AddCheckTool(ID_Modify, "Modified", art(wxART_EDIT), wxBitmapBundle(),
                        "The same command as File > Mark as Modified");
    tools->ToggleTool(ID_Modify, m_modified);
    // A tool with a drop-down menu next to it.
    tools->AddTool(ID_Colour, "Colour", art(wxART_TIP), "Click the arrow for a menu",
                   wxITEM_DROPDOWN);
    auto* colours = new wxMenu;
    colours->AppendRadioItem(ID_ColourRed, "Red");
    colours->AppendRadioItem(ID_ColourGreen, "Green");
    colours->AppendRadioItem(ID_ColourBlue, "Blue");
    tools->SetDropdownMenu(ID_Colour, colours);

    // Any control can sit in a toolbar; the stretchable space pushes what
    // follows to the right.
    tools->AddStretchableSpace();
    auto* search = new wxSearchCtrl(tools, wxID_ANY, wxString(), wxDefaultPosition,
                                    FromDIP(wxSize(160, -1)), wxTE_PROCESS_ENTER);
    search->SetDescriptiveText("Search");
    search->Bind(wxEVT_SEARCH, [](wxCommandEvent& event) {
        wxLogMessage("Search from the toolbar: \"%s\"", event.GetString());
    });
    tools->AddControl(search, "Search");
    tools->Realize();
}

void BarsFrame::CreateStatus()
{
    wxStatusBar* status = CreateStatusBar(3);
    // Negative widths share the remaining space, positive ones are fixed.
    const int widths[] = {-1, FromDIP(150), FromDIP(90)};
    status->SetStatusWidths(3, widths);
    const int styles[] = {wxSB_NORMAL, wxSB_SUNKEN, wxSB_FLAT};
    status->SetStatusStyles(3, styles);
    SetStatusText("Help for menu items and tools appears here", 0);

    // A control inside a field has to be positioned by the program.
    m_gauge = new wxGauge(status, wxID_ANY, 100);
    m_gauge->SetValue(40);
    status->Bind(wxEVT_SIZE, [this](wxSizeEvent& event) {
        event.Skip();
        PlaceGauge();
    });
    PlaceGauge();

    Bind(wxEVT_TIMER, [this](wxTimerEvent&) {
        SetStatusText(wxDateTime::Now().FormatISOTime(), 2);
        m_gauge->SetValue((m_gauge->GetValue() + 5) % 101);
    });
    m_clock.Start(1000);
    SetStatusText(wxDateTime::Now().FormatISOTime(), 2);
}

void BarsFrame::PlaceGauge()
{
    wxRect field;
    if (m_gauge && GetStatusBar()->GetFieldRect(1, field))
        m_gauge->SetSize(field.Deflate(FromDIP(2)));
}

class MenusToolbarsPage : public ui::DemoPage {
public:
    explicit MenusToolbarsPage(wxWindow* parent);
};

MenusToolbarsPage::MenusToolbarsPage(wxWindow* parent) : DemoPage(parent)
{
    AddNote("Menu bars, toolbars and status bars belong to frames, so they are shown in a "
            "window of their own.");

    auto* bars = AddSection("A frame with all three", wxHORIZONTAL);
    bars->Add(ui::ActionButton(Box(bars), "Open the demo frame...", [this] {
                  auto* frame = new BarsFrame(wxGetTopLevelParent(this));
                  frame->CentreOnParent();
                  frame->Show();
              }),
              ui::Cell());

    auto* popup = AddSection("Popup menus work anywhere", wxHORIZONTAL);
    auto* button = new wxButton(Box(popup), wxID_ANY, "Show a menu below this button");
    button->Bind(wxEVT_BUTTON, [button](wxCommandEvent&) {
        wxMenu menu;
        menu.Append(wxID_ANY, "A normal item");
        menu.AppendCheckItem(wxID_ANY, "A check item")->Check();
        auto* submenu = new wxMenu;
        submenu->AppendRadioItem(wxID_ANY, "First choice");
        submenu->AppendRadioItem(wxID_ANY, "Second choice");
        menu.AppendSubMenu(submenu, "A submenu");
        menu.AppendSeparator();
        menu.Append(wxID_ANY, "A disabled item")->Enable(false);
        // The menu is shown at a position relative to the window.
        const int id = button->GetPopupMenuSelectionFromUser(menu, 0, button->GetSize().y);
        if (id != wxID_NONE)
            wxLogMessage("Popup menu: \"%s\" chosen", menu.GetLabelText(id));
        else
            wxLogMessage("Popup menu dismissed");
    });
    popup->Add(button, ui::Cell());
}

WXSHOWCASE_PAGE(MenusToolbarsPage, core::category::kEvents, 60, "Menus, toolbars, status bar",
                "A frame with stock, check, radio and dynamic menu items, recent files, a "
                "toolbar with radio, check and drop-down tools and an embedded control, and a "
                "multi-field status bar containing a gauge.",
                "wxMenuBar", "wxMenu", "wxMenuItem", "wxMenuEvent", "wxToolBar", "wxStatusBar",
                "wxFileHistory", "wxFrame");

}  // namespace
