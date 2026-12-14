#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/dcbuffer.h>
#include <wx/renderer.h>
#include <wx/settings.h>

namespace {

using namespace wxshowcase;

// wxRendererNative draws parts of native controls, in the current theme,
// anywhere: this is what custom controls use to look like the built-in ones.
class RendererCanvas : public wxWindow {
public:
    explicit RendererCanvas(wxWindow* parent)
        : wxWindow(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxFULL_REPAINT_ON_RESIZE)
    {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetMinSize(FromDIP(wxSize(760, 560)));
        Bind(wxEVT_PAINT, &RendererCanvas::OnPaint, this);
    }

private:
    void OnPaint(wxPaintEvent&)
    {
        wxAutoBufferedPaintDC dc(this);
        dc.SetBackground(wxBrush(wxSystemSettings::GetColour(wxSYS_COLOUR_BTNFACE)));
        dc.Clear();
        dc.SetTextForeground(wxSystemSettings::GetColour(wxSYS_COLOUR_BTNTEXT));

        wxRendererNative& renderer = wxRendererNative::Get();

        // One column per state...
        static const struct {
            const char* name;
            int flags;
        } states[] = {
            {"Normal", 0},
            {"wxCONTROL_CURRENT", wxCONTROL_CURRENT},
            {"wxCONTROL_PRESSED", wxCONTROL_PRESSED},
            {"wxCONTROL_DISABLED", wxCONTROL_DISABLED},
            {"wxCONTROL_CHECKED", wxCONTROL_CHECKED},
            {"wxCONTROL_SELECTED", wxCONTROL_SELECTED | wxCONTROL_FOCUSED},
        };
        const int stateCount = static_cast<int>(WXSIZEOF(states));

        const int labelWidth = FromDIP(190);
        const int rowHeight = FromDIP(36);
        const int columnWidth = wxMax(FromDIP(90), (GetClientSize().x - labelWidth) / stateCount);
        const int margin = FromDIP(6);

        dc.SetFont(GetFont().Smaller());
        for (int column = 0; column < stateCount; ++column) {
            dc.DrawLabel(states[column].name,
                         wxRect(labelWidth + column * columnWidth, 0, columnWidth, rowHeight),
                         wxALIGN_CENTRE);
        }
        dc.SetFont(GetFont());

        // ... and one row per element. "draw" gets the cell to draw in.
        int row = 1;
        const auto addRow = [&](const char* name,
                                const std::function<void(const wxRect&, int)>& draw) {
            dc.DrawLabel(name, wxRect(margin, row * rowHeight, labelWidth, rowHeight),
                         wxALIGN_CENTRE_VERTICAL);
            for (int column = 0; column < stateCount; ++column) {
                wxRect cell(labelWidth + column * columnWidth, row * rowHeight, columnWidth,
                            rowHeight);
                cell.Deflate(margin);
                draw(cell, states[column].flags);
            }
            ++row;
        };
        // A rectangle of the given size centred in a cell.
        const auto centred = [](const wxRect& cell, const wxSize& size) {
            return wxRect(size).CentreIn(cell);
        };

        addRow("DrawPushButton()", [&](const wxRect& cell, int flags) {
            renderer.DrawPushButton(this, dc, cell, flags);
        });
        addRow("DrawCheckBox()", [&](const wxRect& cell, int flags) {
            renderer.DrawCheckBox(this, dc, centred(cell, renderer.GetCheckBoxSize(this)), flags);
        });
        addRow("DrawRadioBitmap()", [&](const wxRect& cell, int flags) {
            renderer.DrawRadioBitmap(this, dc, centred(cell, renderer.GetCheckBoxSize(this)),
                                     flags);
        });
        addRow("DrawCheckMark()", [&](const wxRect& cell, int flags) {
            renderer.DrawCheckMark(this, dc, centred(cell, renderer.GetCheckMarkSize(this)),
                                   flags);
        });
        addRow("DrawHeaderButton()", [&](const wxRect& cell, int flags) {
            wxHeaderButtonParams params;
            params.m_labelText = "Column";
            wxRect header = cell;
            header.height = wxMin(cell.height, renderer.GetHeaderButtonHeight(this));
            renderer.DrawHeaderButton(this, dc, header, flags,
                                      flags & wxCONTROL_CHECKED ? wxHDR_SORT_ICON_UP
                                                                : wxHDR_SORT_ICON_NONE,
                                      &params);
        });
        addRow("DrawComboBox()", [&](const wxRect& cell, int flags) {
            renderer.DrawComboBox(this, dc, cell, flags);
        });
        addRow("DrawChoice()", [&](const wxRect& cell, int flags) {
            renderer.DrawChoice(this, dc, cell, flags);
        });
        addRow("DrawTextCtrl()", [&](const wxRect& cell, int flags) {
            renderer.DrawTextCtrl(this, dc, cell, flags);
        });
        addRow("DrawComboBoxDropButton()", [&](const wxRect& cell, int flags) {
            renderer.DrawComboBoxDropButton(this, dc, centred(cell, wxSize(cell.height, cell.height)),
                                            flags);
        });
        addRow("DrawDropArrow()", [&](const wxRect& cell, int flags) {
            renderer.DrawDropArrow(this, dc, centred(cell, FromDIP(wxSize(16, 16))), flags);
        });
        addRow("DrawTreeItemButton()", [&](const wxRect& cell, int flags) {
            // wxCONTROL_EXPANDED is what matters to this one.
            renderer.DrawTreeItemButton(this, dc, centred(cell, FromDIP(wxSize(16, 16))),
                                        flags & wxCONTROL_CHECKED ? int(wxCONTROL_EXPANDED) : flags);
        });
        addRow("DrawCollapseButton()", [&](const wxRect& cell, int flags) {
            renderer.DrawCollapseButton(this, dc,
                                        centred(cell, renderer.GetCollapseButtonSize(this, dc)),
                                        flags & wxCONTROL_CHECKED ? int(wxCONTROL_EXPANDED) : flags);
        });
        addRow("DrawItemSelectionRect()", [&](const wxRect& cell, int flags) {
            renderer.DrawItemSelectionRect(this, dc, cell, flags);
            renderer.DrawItemText(this, dc, "Item text", cell, wxALIGN_CENTRE, flags);
        });
        addRow("DrawFocusRect()", [&](const wxRect& cell, int flags) {
            renderer.DrawFocusRect(this, dc, cell, flags);
        });
        addRow("DrawGauge()", [&](const wxRect& cell, int flags) {
            wxRect gauge = cell;
            gauge.Deflate(0, cell.height / 4);
            renderer.DrawGauge(this, dc, gauge, 65, 100, flags);
        });
#ifdef wxHAS_DRAW_TITLE_BAR_BITMAP
        addRow("DrawTitleBarBitmap()", [&](const wxRect& cell, int flags) {
            renderer.DrawTitleBarBitmap(this, dc, centred(cell, FromDIP(wxSize(20, 20))),
                                        wxTITLEBAR_BUTTON_CLOSE, flags);
        });
#endif
        // The splitter sash spans the whole width.
        dc.DrawLabel("DrawSplitterSash()", wxRect(margin, row * rowHeight, labelWidth, rowHeight),
                     wxALIGN_CENTRE_VERTICAL);
        renderer.DrawSplitterSash(this, dc, GetClientSize(), row * rowHeight + rowHeight / 2,
                                  wxHORIZONTAL);
    }
};

class RendererPage : public ui::DemoPage {
public:
    explicit RendererPage(wxWindow* parent) : DemoPage(parent)
    {
        const wxRendererVersion version = wxRendererNative::Get().GetVersion();
        AddNote(wxString::Format(
            "Everything below is drawn in a paint handler by wxRendererNative (version %d.%d): "
            "none of it is a real control.",
            version.version, version.age));
        Root()->Add(new RendererCanvas(this), wxSizerFlags(1).Expand().Border());
    }
};

WXSHOWCASE_PAGE(RendererPage, core::category::kGraphics, 70, "wxRendererNative",
                "Parts of the native controls (buttons, check marks, headers, combo boxes, "
                "selection, gauges...) drawn by hand in each of their states, as custom "
                "controls do.",
                "wxRendererNative", "wxHeaderButtonParams", "wxAutoBufferedPaintDC");

}  // namespace
