#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/dc.h>
#include <wx/dcclient.h>
#include <wx/listctrl.h>
#include <wx/log.h>
#include <wx/settings.h>
#include <wx/vlbox.h>

namespace {

using namespace wxshowcase;

#define SYSTEM_COLOUR(name) {#name, name}
const struct {
    const char* name;
    wxSystemColour id;
} kSystemColours[] = {
    SYSTEM_COLOUR(wxSYS_COLOUR_WINDOW),          SYSTEM_COLOUR(wxSYS_COLOUR_WINDOWTEXT),
    SYSTEM_COLOUR(wxSYS_COLOUR_HIGHLIGHT),       SYSTEM_COLOUR(wxSYS_COLOUR_HIGHLIGHTTEXT),
    SYSTEM_COLOUR(wxSYS_COLOUR_BTNFACE),         SYSTEM_COLOUR(wxSYS_COLOUR_BTNTEXT),
    SYSTEM_COLOUR(wxSYS_COLOUR_BTNSHADOW),       SYSTEM_COLOUR(wxSYS_COLOUR_BTNHIGHLIGHT),
    SYSTEM_COLOUR(wxSYS_COLOUR_GRAYTEXT),        SYSTEM_COLOUR(wxSYS_COLOUR_HOTLIGHT),
    SYSTEM_COLOUR(wxSYS_COLOUR_LISTBOX),         SYSTEM_COLOUR(wxSYS_COLOUR_LISTBOXTEXT),
    SYSTEM_COLOUR(wxSYS_COLOUR_LISTBOXHIGHLIGHTTEXT), SYSTEM_COLOUR(wxSYS_COLOUR_GRIDLINES),
    SYSTEM_COLOUR(wxSYS_COLOUR_MENU),            SYSTEM_COLOUR(wxSYS_COLOUR_MENUTEXT),
    SYSTEM_COLOUR(wxSYS_COLOUR_MENUBAR),         SYSTEM_COLOUR(wxSYS_COLOUR_MENUHILIGHT),
    SYSTEM_COLOUR(wxSYS_COLOUR_INFOBK),          SYSTEM_COLOUR(wxSYS_COLOUR_INFOTEXT),
    SYSTEM_COLOUR(wxSYS_COLOUR_ACTIVECAPTION),   SYSTEM_COLOUR(wxSYS_COLOUR_CAPTIONTEXT),
    SYSTEM_COLOUR(wxSYS_COLOUR_INACTIVECAPTION), SYSTEM_COLOUR(wxSYS_COLOUR_INACTIVECAPTIONTEXT),
    SYSTEM_COLOUR(wxSYS_COLOUR_ACTIVEBORDER),    SYSTEM_COLOUR(wxSYS_COLOUR_WINDOWFRAME),
    SYSTEM_COLOUR(wxSYS_COLOUR_APPWORKSPACE),    SYSTEM_COLOUR(wxSYS_COLOUR_DESKTOP),
    SYSTEM_COLOUR(wxSYS_COLOUR_SCROLLBAR),       SYSTEM_COLOUR(wxSYS_COLOUR_3DDKSHADOW),
    SYSTEM_COLOUR(wxSYS_COLOUR_3DLIGHT),
};
#undef SYSTEM_COLOUR

// The system colours, read again every time they are painted, so that the
// list follows a change of theme.
class SystemColourList : public wxVListBox {
public:
    explicit SystemColourList(wxWindow* parent)
        : wxVListBox(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_THEME)
    {
        SetItemCount(WXSIZEOF(kSystemColours));
    }

protected:
    wxCoord OnMeasureItem(size_t) const override { return GetCharHeight() + FromDIP(8); }

    void OnDrawItem(wxDC& dc, const wxRect& rect, size_t n) const override
    {
        const wxColour colour = wxSystemSettings::GetColour(kSystemColours[n].id);
        dc.SetPen(wxPen(wxSystemSettings::GetColour(wxSYS_COLOUR_GRAYTEXT)));
        dc.SetBrush(wxBrush(colour));
        dc.DrawRectangle(rect.x + FromDIP(4), rect.y + FromDIP(2), FromDIP(40),
                         rect.height - FromDIP(4));
        dc.SetFont(GetFont());
        dc.SetTextForeground(wxSystemSettings::GetColour(
            IsSelected(n) ? wxSYS_COLOUR_HIGHLIGHTTEXT : wxSYS_COLOUR_WINDOWTEXT));
        const int y = rect.y + (rect.height - dc.GetCharHeight()) / 2;
        dc.DrawText(kSystemColours[n].name, rect.x + FromDIP(52), y);
        const wxString hex = colour.GetAsString(wxC2S_HTML_SYNTAX);
        dc.DrawText(hex, rect.GetRight() - dc.GetTextExtent(hex).x - FromDIP(8), y);
    }
};

class AppearancePage : public wxPanel {
public:
    explicit AppearancePage(wxWindow* parent);

private:
    void FillSummary();
    void FillMetrics();

    wxStaticText* m_summary = nullptr;
    wxListView* m_metrics = nullptr;
};

AppearancePage::AppearancePage(wxWindow* parent) : wxPanel(parent)
{
    auto* top = new wxStaticBoxSizer(wxVERTICAL, this, "wxSystemAppearance and high DPI");
    m_summary = ui::Label(top->GetStaticBox(), wxString());
    top->Add(m_summary, ui::Fill());
    top->Add(ui::Note(top->GetStaticBox(),
                      "View > Appearance in the main menu, or the --appearance command line "
                      "option, selects light or dark mode with wxApp::SetAppearance()."),
             wxSizerFlags().Border(wxLEFT | wxRIGHT | wxBOTTOM));

    auto* colours = new wxStaticBoxSizer(wxVERTICAL, this, "wxSystemSettings::GetColour()");
    auto* colourList = new SystemColourList(colours->GetStaticBox());
    colours->Add(colourList, ui::Fill(1));

    auto* metrics = new wxStaticBoxSizer(wxVERTICAL, this, "Fonts and metrics");
    m_metrics = new wxListView(metrics->GetStaticBox(), wxID_ANY, wxDefaultPosition,
                               wxDefaultSize, wxLC_REPORT);
    m_metrics->AppendColumn("Setting", wxLIST_FORMAT_LEFT, FromDIP(220));
    m_metrics->AppendColumn("Value", wxLIST_FORMAT_LEFT, FromDIP(260));
    metrics->Add(m_metrics, ui::Fill(1));

    auto* bottom = new wxBoxSizer(wxHORIZONTAL);
    bottom->Add(colours, ui::Fill(1));
    bottom->Add(metrics, ui::Fill(1));

    auto* sizer = new wxBoxSizer(wxVERTICAL);
    sizer->Add(top, ui::Fill());
    sizer->Add(bottom, wxSizerFlags(1).Expand());
    SetSizer(sizer);

    FillSummary();
    FillMetrics();

    // Sent to all windows when the user changes the theme or its colours...
    Bind(wxEVT_SYS_COLOUR_CHANGED, [this, colourList](wxSysColourChangedEvent& event) {
        event.Skip();
        wxLogMessage("wxEVT_SYS_COLOUR_CHANGED: the system colours were changed");
        FillSummary();
        FillMetrics();
        colourList->Refresh();
    });
    // ... and when the window moves to a display with another scale factor.
    Bind(wxEVT_DPI_CHANGED, [this](wxDPIChangedEvent& event) {
        event.Skip();
        wxLogMessage("wxEVT_DPI_CHANGED: from %d to %d DPI", event.GetOldDPI().x,
                     event.GetNewDPI().x);
        FillSummary();
        FillMetrics();
    });
}

void AppearancePage::FillSummary()
{
    const wxSystemAppearance appearance = wxSystemSettings::GetAppearance();
    const wxSize dpi = GetDPI();
    const wxString name = appearance.GetName();
    m_summary->SetLabel(wxString::Format(
        "Appearance: %s%s\n"
        "    this program is dark: %s, other programs: %s, the system itself: %s\n"
        "    wxSystemSettings::SelectLightDark(*wxBLACK, *wxWHITE) gives %s\n"
        "Resolution of this window: %d DPI, scale factor %.2f\n"
        "    FromDIP(100) = %d pixels, ToDIP(100) = %d DIPs, content scale factor %.2f",
        name.empty() ? wxString("(the platform does not name its themes)") : name,
        appearance.IsUsingDarkBackground() ? ", with a dark background" : "",
        appearance.IsDark() ? "yes" : "no", appearance.AreAppsDark() ? "yes" : "no",
        appearance.IsSystemDark() ? "yes" : "no",
        wxSystemSettings::SelectLightDark(*wxBLACK, *wxWHITE).GetAsString(wxC2S_NAME), dpi.x,
        GetDPIScaleFactor(), FromDIP(100), ToDIP(100), GetContentScaleFactor()));
    Layout();
}

void AppearancePage::FillMetrics()
{
    m_metrics->DeleteAllItems();
    const auto add = [this](const wxString& name, const wxString& value) {
        const long row = m_metrics->InsertItem(m_metrics->GetItemCount(), name);
        m_metrics->SetItem(row, 1, value);
    };

    const std::pair<const char*, wxSystemFont> fonts[] = {
        {"wxSYS_DEFAULT_GUI_FONT", wxSYS_DEFAULT_GUI_FONT},
        {"wxSYS_SYSTEM_FONT", wxSYS_SYSTEM_FONT},
        {"wxSYS_ANSI_FIXED_FONT", wxSYS_ANSI_FIXED_FONT},
        {"wxSYS_ANSI_VAR_FONT", wxSYS_ANSI_VAR_FONT},
    };
    for (const auto& [name, id] : fonts) {
        const wxFont font = wxSystemSettings::GetFont(id);
        add(name, font.IsOk() ? font.GetNativeFontInfoUserDesc() : wxString("not available"));
    }

    const std::pair<const char*, wxSystemMetric> metrics[] = {
        {"wxSYS_SCREEN_X", wxSYS_SCREEN_X},         {"wxSYS_SCREEN_Y", wxSYS_SCREEN_Y},
        {"wxSYS_MOUSE_BUTTONS", wxSYS_MOUSE_BUTTONS}, {"wxSYS_DCLICK_MSEC", wxSYS_DCLICK_MSEC},
        {"wxSYS_DCLICK_X", wxSYS_DCLICK_X},         {"wxSYS_DRAG_X", wxSYS_DRAG_X},
        {"wxSYS_CURSOR_X", wxSYS_CURSOR_X},         {"wxSYS_ICON_X", wxSYS_ICON_X},
        {"wxSYS_SMALLICON_X", wxSYS_SMALLICON_X},   {"wxSYS_VSCROLL_X", wxSYS_VSCROLL_X},
        {"wxSYS_HSCROLL_Y", wxSYS_HSCROLL_Y},       {"wxSYS_CAPTION_Y", wxSYS_CAPTION_Y},
        {"wxSYS_MENU_Y", wxSYS_MENU_Y},             {"wxSYS_BORDER_X", wxSYS_BORDER_X},
        {"wxSYS_EDGE_X", wxSYS_EDGE_X},             {"wxSYS_FRAMESIZE_X", wxSYS_FRAMESIZE_X},
        {"wxSYS_CARET_ON_MSEC", wxSYS_CARET_ON_MSEC},
    };
    for (const auto& [name, id] : metrics) {
        // Some metrics depend on the window (and its display); -1 means
        // that the platform has no such notion.
        const int value = wxSystemSettings::GetMetric(id, wxGetTopLevelParent(this));
        add(name, value == -1 ? wxString("not available") : wxString::Format("%d", value));
    }

    const std::pair<const char*, wxSystemFeature> features[] = {
        {"wxSYS_CAN_DRAW_FRAME_DECORATIONS", wxSYS_CAN_DRAW_FRAME_DECORATIONS},
        {"wxSYS_CAN_ICONIZE_FRAME", wxSYS_CAN_ICONIZE_FRAME},
        {"wxSYS_TABLET_PRESENT", wxSYS_TABLET_PRESENT},
    };
    for (const auto& [name, id] : features)
        add(name, wxSystemSettings::HasFeature(id) ? "yes" : "no");
}

WXSHOWCASE_PAGE(AppearancePage, core::category::kDesktop, 30, "Appearance, dark mode, high DPI",
                "What the program can learn about the look of the system: light or dark "
                "appearance, the resolution and scale factor, system colours, fonts and "
                "metrics, and the events sent when they change.",
                "wxSystemSettings", "wxSystemAppearance", "wxSysColourChangedEvent",
                "wxDPIChangedEvent", "wxApp");

}  // namespace
