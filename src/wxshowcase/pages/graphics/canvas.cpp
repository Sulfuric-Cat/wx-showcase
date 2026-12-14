#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/clipbrd.h>
#include <wx/clrpicker.h>
#include <wx/dcbuffer.h>
#include <wx/dcgraph.h>
#include <wx/dcmemory.h>
#include <wx/dcsvg.h>
#include <wx/filedlg.h>
#include <wx/log.h>
#include <wx/overlay.h>
#include <wx/settings.h>
#include <wx/spinctrl.h>

#include <algorithm>
#include <cmath>
#include <vector>

namespace {

using namespace wxshowcase;

struct Stroke {
    wxColour colour;
    int width = 1;
    std::vector<wxPoint> points;
};

// A freehand drawing surface.
//  - left button: draw (the mouse is captured, so the stroke continues when
//    the pointer leaves the window);
//  - right button: drag a rubber band, shown with wxOverlay, and erase the
//    strokes inside it.
class ScribbleCanvas : public wxWindow {
public:
    explicit ScribbleCanvas(wxWindow* parent)
        : wxWindow(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                   wxFULL_REPAINT_ON_RESIZE | wxBORDER_THEME)
    {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetCursor(wxCursor(wxCURSOR_PENCIL));
        SetMinSize(FromDIP(wxSize(400, 300)));

        Bind(wxEVT_PAINT, &ScribbleCanvas::OnPaint, this);
        Bind(wxEVT_LEFT_DOWN, &ScribbleCanvas::OnLeftDown, this);
        Bind(wxEVT_RIGHT_DOWN, &ScribbleCanvas::OnRightDown, this);
        Bind(wxEVT_MOTION, &ScribbleCanvas::OnMotion, this);
        Bind(wxEVT_LEFT_UP, &ScribbleCanvas::OnButtonUp, this);
        Bind(wxEVT_RIGHT_UP, &ScribbleCanvas::OnButtonUp, this);
        // Must be handled by every window that captures the mouse: the
        // capture can be taken away at any time, e.g. by Alt+Tab.
        Bind(wxEVT_MOUSE_CAPTURE_LOST, [this](wxMouseCaptureLostEvent&) { EndDrag(false); });

        AddSample();
    }

    void SetPen(const wxColour& colour, int width)
    {
        m_colour = colour;
        m_width = width;
    }

    void Undo()
    {
        if (!m_strokes.empty()) {
            m_strokes.pop_back();
            Refresh();
        }
    }

    void Clear()
    {
        m_strokes.clear();
        Refresh();
    }

    size_t GetStrokeCount() const { return m_strokes.size(); }

    // The same drawing code serves the screen, bitmaps and SVG files.
    void Draw(wxDC& dc) const
    {
        dc.SetBackground(*wxWHITE_BRUSH);
        dc.Clear();
        for (const Stroke& stroke : m_strokes) {
            wxPen pen(stroke.colour, stroke.width);
            pen.SetCap(wxCAP_ROUND);
            pen.SetJoin(wxJOIN_ROUND);
            dc.SetPen(pen);
            if (stroke.points.size() == 1)
                dc.DrawLine(stroke.points[0], stroke.points[0]);
            else
                dc.DrawLines(static_cast<int>(stroke.points.size()), stroke.points.data());
        }
    }

    wxBitmap ToBitmap() const
    {
        wxBitmap bitmap(GetClientSize());
        wxMemoryDC memory(bitmap);
        wxGCDC dc(memory);  // anti-aliased
        Draw(dc);
        memory.SelectObject(wxNullBitmap);
        return bitmap;
    }

private:
    enum class Drag { None, Drawing, Selecting };

    void AddSample()
    {
        Stroke wave;
        wave.colour = wxColour(41, 128, 185);
        wave.width = FromDIP(4);
        for (int x = 0; x < 300; x += 4) {
            wave.points.push_back(FromDIP(wxPoint(40 + x, 90)) +
                                  wxPoint(0, static_cast<int>(FromDIP(30) * std::sin(x / 22.0))));
        }
        m_strokes.push_back(wave);
    }

    void OnPaint(wxPaintEvent&)
    {
        wxAutoBufferedPaintDC paint(this);
        wxGCDC dc(paint);
        Draw(dc);
    }

    void OnLeftDown(wxMouseEvent& event)
    {
        if (m_drag != Drag::None)
            return;
        Stroke stroke;
        stroke.colour = m_colour;
        stroke.width = m_width;
        stroke.points.push_back(event.GetPosition());
        m_strokes.push_back(stroke);
        m_drag = Drag::Drawing;
        CaptureMouse();
        Refresh();
    }

    void OnRightDown(wxMouseEvent& event)
    {
        if (m_drag != Drag::None)
            return;
        m_anchor = m_current = event.GetPosition();
        m_drag = Drag::Selecting;
        CaptureMouse();
    }

    void OnMotion(wxMouseEvent& event)
    {
        if (m_drag == Drag::Drawing) {
            m_strokes.back().points.push_back(event.GetPosition());
            Refresh();
        } else if (m_drag == Drag::Selecting) {
            m_current = event.GetPosition();
            // The overlay is a layer above the window: drawing the rubber
            // band on it does not require repainting the strokes below.
            wxOverlayDC dc(m_overlay, this);
            dc.Clear();
            dc.SetPen(wxPen(wxColour(192, 57, 43), FromDIP(1), wxPENSTYLE_SHORT_DASH));
            dc.SetBrush(*wxTRANSPARENT_BRUSH);
            dc.DrawRectangle(wxRect(m_anchor, m_current));
        }
    }

    void OnButtonUp(wxMouseEvent&) { EndDrag(true); }

    void EndDrag(bool completed)
    {
        const Drag drag = m_drag;
        m_drag = Drag::None;
        if (HasCapture())
            ReleaseMouse();

        if (drag == Drag::Selecting) {
            m_overlay.Reset();
            if (completed) {
                const wxRect area(m_anchor, m_current);
                const size_t before = m_strokes.size();
                // Erase the strokes that lie entirely inside the rectangle.
                m_strokes.erase(std::remove_if(m_strokes.begin(), m_strokes.end(),
                                               [&area](const Stroke& stroke) {
                                                   return std::all_of(
                                                       stroke.points.begin(),
                                                       stroke.points.end(),
                                                       [&area](const wxPoint& point) {
                                                           return area.Contains(point);
                                                       });
                                               }),
                                m_strokes.end());
                wxLogMessage("Rubber band %d x %d: %zu stroke(s) erased", area.width,
                             area.height, before - m_strokes.size());
            }
            Refresh();
        } else if (drag == Drag::Drawing && completed) {
            wxLogMessage("Stroke with %zu points", m_strokes.back().points.size());
        }
    }

    std::vector<Stroke> m_strokes;
    wxColour m_colour{192, 57, 43};
    int m_width = 3;
    Drag m_drag = Drag::None;
    wxPoint m_anchor, m_current;
    wxOverlay m_overlay;
};

class CanvasPage : public wxPanel {
public:
    explicit CanvasPage(wxWindow* parent);
};

CanvasPage::CanvasPage(wxWindow* parent) : wxPanel(parent)
{
    auto* canvas = new ScribbleCanvas(this);
    auto* colour = new wxColourPickerCtrl(this, wxID_ANY, wxColour(192, 57, 43));
    auto* width = new wxSpinCtrl(this, wxID_ANY, wxString(), wxDefaultPosition, wxDefaultSize,
                                 wxSP_ARROW_KEYS, 1, 40, 3);
    canvas->SetPen(colour->GetColour(), FromDIP(3));

    const auto updatePen = [this, canvas, colour, width] {
        canvas->SetPen(colour->GetColour(), FromDIP(width->GetValue()));
    };
    colour->Bind(wxEVT_COLOURPICKER_CHANGED, [updatePen](wxColourPickerEvent&) { updatePen(); });
    width->Bind(wxEVT_SPINCTRL, [updatePen](wxSpinEvent&) { updatePen(); });

    auto* bar = new wxWrapSizer(wxHORIZONTAL, wxREMOVE_LEADING_SPACES);
    bar->Add(ui::Label(this, "Colour:"), ui::Cell());
    bar->Add(colour, ui::Cell());
    bar->Add(ui::Label(this, "Width:"), ui::Cell());
    bar->Add(width, ui::Cell());
    bar->Add(ui::ActionButton(this, "Undo", [canvas] { canvas->Undo(); }), ui::Cell());
    bar->Add(ui::ActionButton(this, "Clear", [canvas] { canvas->Clear(); }), ui::Cell());
    bar->Add(ui::ActionButton(this, "Copy", [canvas] {
                 // wxClipboardLocker opens the clipboard and closes it again.
                 const wxClipboardLocker lock;
                 if (!!lock && wxTheClipboard->SetData(new wxBitmapDataObject(canvas->ToBitmap())))
                     wxLogMessage("The drawing is on the clipboard as a bitmap.");
             }),
             ui::Cell());
    bar->Add(ui::ActionButton(this, "Save as PNG...", [this, canvas] {
                 wxFileDialog dialog(this, "Save the drawing", wxString(), "drawing.png",
                                     "PNG images (*.png)|*.png", wxFD_SAVE | wxFD_OVERWRITE_PROMPT);
                 if (dialog.ShowModal() == wxID_OK &&
                     canvas->ToBitmap().SaveFile(dialog.GetPath(), wxBITMAP_TYPE_PNG))
                     wxLogMessage("Saved %s", dialog.GetPath());
             }),
             ui::Cell());
    bar->Add(ui::ActionButton(this, "Save as SVG...", [this, canvas] {
                 wxFileDialog dialog(this, "Save the drawing", wxString(), "drawing.svg",
                                     "SVG images (*.svg)|*.svg", wxFD_SAVE | wxFD_OVERWRITE_PROMPT);
                 if (dialog.ShowModal() != wxID_OK)
                     return;
                 // wxSVGFileDC turns the same wxDC calls into vector graphics.
                 const wxSize size = canvas->GetClientSize();
                 wxSVGFileDC dc(dialog.GetPath(), size.x, size.y, 96.0, "wxShowcase drawing");
                 canvas->Draw(dc);
                 wxLogMessage("Saved %s (%zu strokes as SVG polylines)", dialog.GetPath(),
                              canvas->GetStrokeCount());
             }),
             ui::Cell());

    auto* sizer = new wxBoxSizer(wxVERTICAL);
    sizer->Add(bar, wxSizerFlags().Expand());
    sizer->Add(canvas, wxSizerFlags(1).Expand().Border(wxLEFT | wxRIGHT));
    sizer->Add(ui::Note(this, "Left button: draw. Right button: drag a rectangle to erase the "
                              "strokes inside it."),
               wxSizerFlags().Border());
    SetSizer(sizer);
}

WXSHOWCASE_PAGE(CanvasPage, core::category::kGraphics, 40, "Interactive canvas",
                "A freehand drawing surface: mouse capture, buffered anti-aliased painting, a "
                "rubber band on an overlay, and output of the same drawing to the clipboard, "
                "a PNG file and an SVG file.",
                "wxWindow", "wxMouseEvent", "wxMouseCaptureLostEvent", "wxOverlay",
                "wxOverlayDC", "wxGCDC", "wxMemoryDC", "wxSVGFileDC", "wxClipboard",
                "wxBitmapDataObject");

}  // namespace
