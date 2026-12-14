#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/dcbuffer.h>
#include <wx/display.h>
#include <wx/log.h>
#include <wx/settings.h>

namespace {

using namespace wxshowcase;

// Draws all the displays to scale, with their work areas and the main window.
class DisplayMap : public wxWindow {
public:
    explicit DisplayMap(wxWindow* parent)
        : wxWindow(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                   wxFULL_REPAINT_ON_RESIZE | wxBORDER_THEME)
    {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetMinSize(FromDIP(wxSize(300, 180)));
        Bind(wxEVT_PAINT, &DisplayMap::OnPaint, this);
    }

private:
    void OnPaint(wxPaintEvent&)
    {
        wxAutoBufferedPaintDC dc(this);
        dc.SetBackground(wxBrush(wxSystemSettings::GetColour(wxSYS_COLOUR_APPWORKSPACE)));
        dc.Clear();

        // The desktop is the union of the displays.
        wxRect desktop;
        const unsigned count = wxDisplay::GetCount();
        for (unsigned i = 0; i < count; ++i)
            desktop.Union(wxDisplay(i).GetGeometry());
        if (desktop.IsEmpty())
            return;

        const wxSize client = GetClientSize();
        const int margin = FromDIP(12);
        const double scale = wxMin(static_cast<double>(client.x - 2 * margin) / desktop.width,
                                   static_cast<double>(client.y - 2 * margin) / desktop.height);
        const auto map = [&](const wxRect& rect) {
            return wxRect(margin + static_cast<int>((rect.x - desktop.x) * scale),
                          margin + static_cast<int>((rect.y - desktop.y) * scale),
                          static_cast<int>(rect.width * scale),
                          static_cast<int>(rect.height * scale));
        };

        for (unsigned i = 0; i < count; ++i) {
            const wxDisplay display(i);
            dc.SetPen(wxPen(*wxBLACK, FromDIP(2)));
            dc.SetBrush(wxBrush(wxColour(44, 62, 80)));
            dc.DrawRectangle(map(display.GetGeometry()));
            // The client area excludes task bars, docks and menu bars.
            dc.SetPen(*wxTRANSPARENT_PEN);
            dc.SetBrush(wxBrush(wxColour(52, 152, 219)));
            dc.DrawRectangle(map(display.GetClientArea()).Deflate(FromDIP(2)));
            dc.SetTextForeground(*wxWHITE);
            dc.SetFont(GetFont().Bold());
            dc.DrawLabel(wxString::Format("%u%s", i + 1, display.IsPrimary() ? " (primary)" : ""),
                         map(display.GetGeometry()), wxALIGN_CENTRE);
        }

        // Where the main window of the program is.
        if (const wxWindow* top = wxGetTopLevelParent(this)) {
            dc.SetPen(wxPen(wxColour(241, 196, 15), FromDIP(2)));
            dc.SetBrush(wxBrush(wxColour(241, 196, 15, 90)));
            dc.DrawRectangle(map(top->GetScreenRect()));
        }
    }
};

class DisplaysPage : public wxPanel {
public:
    explicit DisplaysPage(wxWindow* parent);

private:
    void Describe();

    wxTextCtrl* m_text = nullptr;
    DisplayMap* m_map = nullptr;
};

DisplaysPage::DisplaysPage(wxWindow* parent) : wxPanel(parent)
{
    m_map = new DisplayMap(this);
    m_text = ui::NewOutput(this, 12);

    auto* sizer = new wxBoxSizer(wxVERTICAL);
    auto* bar = new wxBoxSizer(wxHORIZONTAL);
    bar->Add(ui::ActionButton(this, "Refresh", [this] { Describe(); }), ui::Cell());
    bar->Add(ui::Note(this, "Dark: the displays. Blue: their work areas. Yellow: the window of "
                            "this program."),
             ui::Cell());
    sizer->Add(bar);
    sizer->Add(m_map, wxSizerFlags(1).Expand().Border(wxLEFT | wxRIGHT));
    sizer->Add(m_text, wxSizerFlags(1).Expand().Border());
    SetSizer(sizer);
    Describe();

    // Displays can be plugged in, removed or reconfigured at any time.
    Bind(wxEVT_DISPLAY_CHANGED, [this](wxDisplayChangedEvent& event) {
        event.Skip();
        wxLogMessage("wxEVT_DISPLAY_CHANGED");
        Describe();
    });
}

void DisplaysPage::Describe()
{
    wxString text;
    const unsigned count = wxDisplay::GetCount();
    const int current = wxDisplay::GetFromWindow(this);
    text << count << (count == 1 ? " display" : " displays") << ", this window is on display "
         << current + 1 << "\n";

    for (unsigned i = 0; i < count; ++i) {
        const wxDisplay display(i);
        const wxRect geometry = display.GetGeometry();
        const wxRect work = display.GetClientArea();
        const wxSize ppi = display.GetPPI();
        const wxVideoMode mode = display.GetCurrentMode();
        text << wxString::Format(
            "\nDisplay %u%s%s\n"
            "    geometry     %d x %d at (%d, %d)\n"
            "    work area    %d x %d at (%d, %d)\n"
            "    resolution   %d x %d PPI, scale factor %.2f (standard PPI: %d)\n"
            "    video mode   %d x %d, %d bits per pixel, %d Hz\n",
            i + 1, display.IsPrimary() ? " (primary)" : "",
            display.GetName().empty() ? wxString() : ", \"" + display.GetName() + "\"",
            geometry.width, geometry.height, geometry.x, geometry.y, work.width, work.height,
            work.x, work.y, ppi.x, ppi.y, display.GetScaleFactor(), wxDisplay::GetStdPPIValue(),
            mode.GetWidth(), mode.GetHeight(), mode.GetDepth(), mode.refresh);

        // All the modes the display supports (where the platform tells).
        const wxArrayVideoModes modes = display.GetModes();
        if (!modes.empty())
            text << "    " << modes.size() << " video modes available\n";
    }
    m_text->ChangeValue(text);
    m_map->Refresh();
}

WXSHOWCASE_PAGE(DisplaysPage, core::category::kDesktop, 40, "Displays",
                "The monitors of the system: their arrangement drawn to scale, geometry, "
                "work area, resolution, scale factor and video modes.",
                "wxDisplay", "wxVideoMode", "wxDisplayChangedEvent");

}  // namespace
