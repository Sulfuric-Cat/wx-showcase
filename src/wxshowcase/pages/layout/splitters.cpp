#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/dcclient.h>
#include <wx/log.h>
#include <wx/settings.h>
#include <wx/splitter.h>

namespace {

using namespace wxshowcase;

// A scrolled window with a virtual area much larger than what is visible.
class BigCanvas : public wxScrolled<wxWindow> {
public:
    explicit BigCanvas(wxWindow* parent)
        : wxScrolled<wxWindow>(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                               wxHSCROLL | wxVSCROLL | wxFULL_REPAINT_ON_RESIZE)
    {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        m_cell = FromDIP(80);
        SetVirtualSize(kColumns * m_cell, kRows * m_cell);
        SetScrollRate(FromDIP(10), FromDIP(10));
        Bind(wxEVT_PAINT, &BigCanvas::OnPaint, this);
    }

private:
    static constexpr int kColumns = 40;
    static constexpr int kRows = 40;

    void OnPaint(wxPaintEvent&)
    {
        wxPaintDC dc(this);
        DoPrepareDC(dc);  // shifts the origin by the scroll position
        dc.SetBackground(wxBrush(wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOW)));
        dc.Clear();
        dc.SetTextForeground(wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT));
        dc.SetPen(wxPen(wxSystemSettings::GetColour(wxSYS_COLOUR_GRAYTEXT)));

        // Only the cells that are visible need to be drawn.
        const wxPoint topLeft = CalcUnscrolledPosition(wxPoint(0, 0));
        const wxSize client = GetClientSize();
        const int firstColumn = topLeft.x / m_cell;
        const int firstRow = topLeft.y / m_cell;
        const int lastColumn = wxMin(kColumns - 1, (topLeft.x + client.x) / m_cell);
        const int lastRow = wxMin(kRows - 1, (topLeft.y + client.y) / m_cell);
        for (int row = firstRow; row <= lastRow; ++row) {
            for (int column = firstColumn; column <= lastColumn; ++column) {
                const wxRect cell(column * m_cell, row * m_cell, m_cell, m_cell);
                dc.SetBrush((row + column) % 2
                                ? wxBrush(wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOW))
                                : wxBrush(wxSystemSettings::GetColour(wxSYS_COLOUR_BTNFACE)));
                dc.DrawRectangle(cell);
                dc.DrawLabel(wxString::Format("%c%d", 'A' + column % 26, row + 1), cell,
                             wxALIGN_CENTRE);
            }
        }
    }

    int m_cell;
};

class SplittersPage : public wxPanel {
public:
    explicit SplittersPage(wxWindow* parent);
};

SplittersPage::SplittersPage(wxWindow* parent) : wxPanel(parent)
{
    // Two nested splitters: left | (top / bottom).
    auto* outer = new wxSplitterWindow(this, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                       wxSP_3D | wxSP_LIVE_UPDATE);
    auto* inner = new wxSplitterWindow(outer, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                       wxSP_3D | wxSP_LIVE_UPDATE);

    auto* left = new wxPanel(outer);
    auto* leftSizer = new wxBoxSizer(wxVERTICAL);
    leftSizer->Add(ui::Label(left, "wxSplitterWindow"), wxSizerFlags().Border());
    leftSizer->Add(ui::Note(left, "Drag the sashes.\nDouble-click one to\nremove a pane."),
                   wxSizerFlags().Border());
    auto* vertical = new wxButton(left, wxID_ANY, "Split left/right");
    auto* horizontal = new wxButton(left, wxID_ANY, "Split top/bottom");
    auto* unsplit = new wxButton(left, wxID_ANY, "Unsplit");
    auto* live = new wxCheckBox(left, wxID_ANY, "Live update");
    live->SetValue(true);
    for (wxWindow* control : {static_cast<wxWindow*>(vertical), static_cast<wxWindow*>(horizontal),
                              static_cast<wxWindow*>(unsplit), static_cast<wxWindow*>(live)})
        leftSizer->Add(control, wxSizerFlags().Expand().Border(wxLEFT | wxRIGHT | wxBOTTOM));
    left->SetSizer(leftSizer);

    auto* canvas = new BigCanvas(inner);
    auto* bottom = new wxPanel(inner);
    auto* bottomSizer = new wxBoxSizer(wxVERTICAL);
    bottomSizer->Add(ui::Label(bottom, "wxScrolled<wxWindow> above: a 40 x 40 grid of cells, "
                                       "of which only the visible ones are painted."),
                     wxSizerFlags().Border());
    bottomSizer->Add(ui::Note(bottom, "Sash gravity 1.0: this pane keeps its height when the "
                                      "window is resized."),
                     wxSizerFlags().Border(wxLEFT | wxRIGHT | wxBOTTOM));
    bottom->SetSizer(bottomSizer);

    outer->SetMinimumPaneSize(FromDIP(120));
    inner->SetMinimumPaneSize(FromDIP(60));
    outer->SplitVertically(left, inner, FromDIP(200));
    inner->SplitHorizontally(canvas, bottom, -FromDIP(90));
    inner->SetSashGravity(1.0);  // all extra space goes to the top pane

    vertical->Bind(wxEVT_BUTTON, [inner, canvas, bottom](wxCommandEvent&) {
        inner->Unsplit();
        bottom->Show();
        inner->SplitVertically(canvas, bottom);
    });
    horizontal->Bind(wxEVT_BUTTON, [this, inner, canvas, bottom](wxCommandEvent&) {
        inner->Unsplit();
        bottom->Show();
        inner->SplitHorizontally(canvas, bottom, -FromDIP(90));
    });
    unsplit->Bind(wxEVT_BUTTON, [inner](wxCommandEvent&) { inner->Unsplit(); });
    live->Bind(wxEVT_CHECKBOX, [outer, inner](wxCommandEvent& event) {
        for (wxSplitterWindow* splitter : {outer, inner}) {
            splitter->SetWindowStyleFlag(event.IsChecked()
                                             ? splitter->GetWindowStyleFlag() | wxSP_LIVE_UPDATE
                                             : splitter->GetWindowStyleFlag() & ~wxSP_LIVE_UPDATE);
        }
    });

    Bind(wxEVT_SPLITTER_SASH_POS_CHANGED, [](wxSplitterEvent& event) {
        wxLogMessage("wxEVT_SPLITTER_SASH_POS_CHANGED: %d", event.GetSashPosition());
        event.Skip();
    });
    Bind(wxEVT_SPLITTER_UNSPLIT, [](wxSplitterEvent&) { wxLogMessage("wxEVT_SPLITTER_UNSPLIT"); });
    Bind(wxEVT_SPLITTER_DOUBLECLICKED, [](wxSplitterEvent& event) {
        wxLogMessage("wxEVT_SPLITTER_DOUBLECLICKED (veto it to keep the pane)");
        event.Skip();
    });
    canvas->Bind(wxEVT_SCROLLWIN_THUMBRELEASE, [canvas](wxScrollWinEvent& event) {
        const wxPoint start = canvas->GetViewStart();
        wxLogMessage("wxEVT_SCROLLWIN_THUMBRELEASE: view starts at scroll unit (%d, %d)", start.x,
                     start.y);
        event.Skip();
    });

    auto* sizer = new wxBoxSizer(wxVERTICAL);
    sizer->Add(outer, wxSizerFlags(1).Expand());
    SetSizer(sizer);
}

WXSHOWCASE_PAGE(SplittersPage, core::category::kLayout, 30, "Splitters and scrolling",
                "Nested splitter windows with sash gravity and minimal pane sizes, and a "
                "scrolled window painting only the visible part of a large virtual area.",
                "wxSplitterWindow", "wxSplitterEvent", "wxScrolled", "wxScrolledWindow",
                "wxScrollWinEvent");

}  // namespace
