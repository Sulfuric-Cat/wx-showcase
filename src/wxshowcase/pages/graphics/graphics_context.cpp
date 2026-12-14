#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/artprov.h>
#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/dcbuffer.h>
#include <wx/graphics.h>
#include <wx/log.h>
#include <wx/settings.h>
#include <wx/timer.h>

#include <cmath>
#include <memory>

namespace {

using namespace wxshowcase;

const double kPi = 3.14159265358979323846;

// wxGraphicsContext draws with floating point coordinates, anti-aliasing,
// alpha blending, paths, gradients and arbitrary transformations.
class GcCanvas : public wxWindow {
public:
    explicit GcCanvas(wxWindow* parent)
        : wxWindow(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxFULL_REPAINT_ON_RESIZE),
          m_timer(this)
    {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetMinSize(FromDIP(wxSize(600, 380)));
        m_bitmap = wxArtProvider::GetBitmap(wxART_HELP_BOOK, wxART_OTHER, FromDIP(wxSize(64, 64)));
        Bind(wxEVT_PAINT, &GcCanvas::OnPaint, this);
        Bind(wxEVT_TIMER, [this](wxTimerEvent&) {
            m_angle += 0.02;
            Refresh();
        });
        Bind(wxEVT_MOTION, [this](wxMouseEvent& event) {
            m_mouse = event.GetPosition();
            if (!m_timer.IsRunning())
                Refresh();
        });
        Bind(wxEVT_LEAVE_WINDOW, [this](wxMouseEvent&) {
            m_mouse = wxPoint(-1, -1);
            Refresh();
        });
    }

    void SetRenderer(wxGraphicsRenderer* renderer)
    {
        m_renderer = renderer;
        Refresh();
    }
    void SetAntialias(bool on)
    {
        m_antialias = on;
        Refresh();
    }
    void Animate(bool on)
    {
        if (on)
            m_timer.Start(30);
        else
            m_timer.Stop();
    }

private:
    void OnPaint(wxPaintEvent&)
    {
        wxAutoBufferedPaintDC dc(this);
        dc.SetBackground(wxBrush(wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOW)));
        dc.Clear();

        wxGraphicsRenderer* renderer = m_renderer ? m_renderer
                                                  : wxGraphicsRenderer::GetDefaultRenderer();
        const std::unique_ptr<wxGraphicsContext> gc(renderer->CreateContextFromUnknownDC(dc));
        if (!gc)
            return;
        gc->SetAntialiasMode(m_antialias ? wxANTIALIAS_DEFAULT : wxANTIALIAS_NONE);

        const wxSize client = GetClientSize();
        const double w = client.x / 3.0, h = client.y / 2.0;
        const wxColour text = wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT);

        const auto cell = [&](int index, const char* title, void (GcCanvas::*paint)(
                                                                wxGraphicsContext&, double,
                                                                double)) {
            // Each cell draws in its own coordinate system; the state
            // (transformation, clipping) is restored afterwards.
            gc->PushState();
            gc->Translate(index % 3 * w, index / 3 * h);
            gc->SetFont(GetFont().Bold(), text);  // the font is not part of the saved state
            gc->DrawText(title, FromDIP(8), FromDIP(4));
            gc->Translate(0, FromDIP(24));
            (this->*paint)(*gc, w, h - FromDIP(24));
            gc->PopState();
        };
        cell(0, "Bezier path, gradient brush", &GcCanvas::PaintPath);
        cell(1, "Alpha blending", &GcCanvas::PaintAlpha);
        cell(2, "Rotation and scaling", &GcCanvas::PaintTransform);
        cell(3, "Radial gradients", &GcCanvas::PaintRadial);
        cell(4, "Layers and clipping", &GcCanvas::PaintLayers);
        cell(5, "Hit testing (move the mouse)", &GcCanvas::PaintHitTest);
    }

    void PaintPath(wxGraphicsContext& gc, double w, double h)
    {
        // A heart made of two cubic Bezier curves.
        wxGraphicsPath path = gc.CreatePath();
        const double cx = w / 2, top = h * 0.3, bottom = h * 0.88;
        path.MoveToPoint(cx, top);
        path.AddCurveToPoint(cx + w * 0.45, h * -0.1, cx + w * 0.45, h * 0.55, cx, bottom);
        path.AddCurveToPoint(cx - w * 0.45, h * 0.55, cx - w * 0.45, h * -0.1, cx, top);
        path.CloseSubpath();

        wxGraphicsGradientStops stops(wxColour(255, 94, 98), wxColour(120, 40, 140));
        stops.Add(wxColour(255, 153, 102), 0.5f);
        gc.SetBrush(gc.CreateLinearGradientBrush(0, 0, w, h, stops));
        gc.SetPen(gc.CreatePen(wxGraphicsPenInfo(wxColour(90, 20, 60)).Width(FromDIP(3))));
        gc.DrawPath(path);
    }

    void PaintAlpha(wxGraphicsContext& gc, double w, double h)
    {
        const double radius = wxMin(w, h) * 0.28;
        const wxColour colours[] = {wxColour(231, 76, 60, 150), wxColour(46, 204, 113, 150),
                                    wxColour(52, 152, 219, 150)};
        gc.SetPen(*wxTRANSPARENT_PEN);
        for (int i = 0; i < 3; ++i) {
            const double angle = m_angle + i * 2 * kPi / 3;
            gc.SetBrush(wxBrush(colours[i]));
            gc.DrawEllipse(w / 2 + std::cos(angle) * radius * 0.6 - radius,
                           h / 2 + std::sin(angle) * radius * 0.6 - radius, 2 * radius,
                           2 * radius);
        }
    }

    void PaintTransform(wxGraphicsContext& gc, double w, double h)
    {
        gc.Translate(w / 2, h / 2);
        gc.Rotate(m_angle);
        const double scale = 0.75 + 0.25 * std::sin(m_angle * 2);
        gc.Scale(scale, scale);

        // The bitmap and the text are transformed like everything else.
        gc.SetInterpolationQuality(wxINTERPOLATION_BEST);
        const double size = wxMin(w, h) * 0.45;
        gc.DrawBitmap(m_bitmap, -size / 2, -size / 2, size, size);
        gc.SetPen(gc.CreatePen(
            wxGraphicsPenInfo(wxColour(41, 128, 185)).Width(FromDIP(2)).Style(wxPENSTYLE_SHORT_DASH)));
        gc.SetBrush(*wxTRANSPARENT_BRUSH);
        gc.DrawRoundedRectangle(-size * 0.8, -size * 0.8, size * 1.6, size * 1.6, size * 0.2);
        gc.SetFont(GetFont(), wxColour(41, 128, 185));
        gc.DrawText("rotated text", -size * 0.7, size * 0.52);
    }

    void PaintRadial(wxGraphicsContext& gc, double w, double h)
    {
        // A sphere: the focus of the gradient is off-centre.
        const double radius = wxMin(w, h) * 0.36;
        const double cx = w / 2, cy = h / 2;
        gc.SetPen(*wxTRANSPARENT_PEN);
        gc.SetBrush(gc.CreateRadialGradientBrush(cx - radius * 0.35, cy - radius * 0.35, cx, cy,
                                                 radius, wxColour(255, 255, 255),
                                                 wxColour(30, 100, 200)));
        gc.DrawEllipse(cx - radius, cy - radius, 2 * radius, 2 * radius);
        // Its shadow, fading out.
        gc.SetBrush(gc.CreateRadialGradientBrush(cx, cy + radius * 1.08, cx, cy + radius * 1.08,
                                                 radius, wxColour(0, 0, 0, 90),
                                                 wxColour(0, 0, 0, 0)));
        gc.PushState();
        gc.Translate(0, (cy + radius * 1.08) * 0.75);
        gc.Scale(1, 0.25);
        gc.DrawEllipse(cx - radius, cy + radius * 0.08, 2 * radius, 2 * radius);
        gc.PopState();
    }

    void PaintLayers(wxGraphicsContext& gc, double w, double h)
    {
        // Stripes clipped to a rounded shape...
        gc.PushState();
        gc.Clip(w * 0.1, h * 0.1, w * 0.8, h * 0.75);
        for (int i = -10; i < 30; ++i) {
            gc.SetPen(gc.CreatePen(wxGraphicsPenInfo(i % 2 ? wxColour(241, 196, 15)
                                                           : wxColour(44, 62, 80))
                                       .Width(FromDIP(9))));
            gc.StrokeLine(i * FromDIP(13), 0, i * FromDIP(13) + h, h);
        }
        gc.PopState();

        // ... and a group of shapes drawn as one half-transparent layer:
        // unlike with a translucent brush, the overlap does not show.
        gc.BeginLayer(0.6);
        gc.SetPen(*wxTRANSPARENT_PEN);
        gc.SetBrush(wxBrush(wxColour(231, 76, 60)));
        gc.DrawRectangle(w * 0.3, h * 0.3, w * 0.3, h * 0.35);
        gc.DrawEllipse(w * 0.45, h * 0.4, w * 0.35, h * 0.4);
        gc.EndLayer();
    }

    void PaintHitTest(wxGraphicsContext& gc, double w, double h)
    {
        // The mouse position, converted to the coordinates of this cell.
        wxGraphicsMatrix matrix = gc.GetTransform();
        matrix.Invert();
        double mx = m_mouse.x, my = m_mouse.y;
        matrix.TransformPoint(&mx, &my);

        const wxColour colours[] = {wxColour(26, 188, 156), wxColour(230, 126, 34),
                                    wxColour(155, 89, 182)};
        for (int i = 0; i < 3; ++i) {
            wxGraphicsPath path = gc.CreatePath();
            const double cx = w * (0.22 + i * 0.28), cy = h * 0.5, r = wxMin(w, h) * 0.2;
            if (i == 0) {
                path.AddCircle(cx, cy, r);
            } else if (i == 1) {
                path.AddRoundedRectangle(cx - r, cy - r, 2 * r, 2 * r, r * 0.3);
            } else {
                path.MoveToPoint(cx, cy - r);
                path.AddLineToPoint(cx + r, cy + r);
                path.AddLineToPoint(cx - r, cy + r);
                path.CloseSubpath();
            }
            // wxGraphicsPath knows whether a point is inside it.
            const bool hovered = m_mouse.x >= 0 && path.Contains(mx, my);
            gc.SetBrush(wxBrush(hovered ? colours[i].ChangeLightness(140) : colours[i]));
            gc.SetPen(gc.CreatePen(
                wxGraphicsPenInfo(wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT))
                    .Width(hovered ? FromDIP(4) : FromDIP(1))));
            gc.DrawPath(path);
        }
    }

    wxGraphicsRenderer* m_renderer = nullptr;
    wxBitmap m_bitmap;
    wxTimer m_timer;
    wxPoint m_mouse{-1, -1};
    double m_angle = 0.4;
    bool m_antialias = true;
};

class GraphicsContextPage : public wxPanel {
public:
    explicit GraphicsContextPage(wxWindow* parent);
};

GraphicsContextPage::GraphicsContextPage(wxWindow* parent) : wxPanel(parent)
{
    auto* canvas = new GcCanvas(this);

    // The renderers available depend on the platform and the build.
    auto* renderers = new wxChoice(this, wxID_ANY);
    const auto addRenderer = [renderers](wxGraphicsRenderer* renderer) {
        if (renderer)
            renderers->Append(renderer->GetName(), renderer);
    };
    addRenderer(wxGraphicsRenderer::GetDefaultRenderer());
#if wxUSE_CAIRO
    addRenderer(wxGraphicsRenderer::GetCairoRenderer());
#endif
#ifdef __WXMSW__
#if wxUSE_GRAPHICS_GDIPLUS
    addRenderer(wxGraphicsRenderer::GetGDIPlusRenderer());
#endif
#if wxUSE_GRAPHICS_DIRECT2D
    addRenderer(wxGraphicsRenderer::GetDirect2DRenderer());
#endif
#endif
    renderers->SetSelection(0);
    renderers->Bind(wxEVT_CHOICE, [canvas, renderers](wxCommandEvent& event) {
        auto* renderer =
            static_cast<wxGraphicsRenderer*>(renderers->GetClientData(event.GetSelection()));
        int major = 0, minor = 0, micro = 0;
        renderer->GetVersion(&major, &minor, &micro);
        wxLogMessage("Renderer: %s %d.%d.%d", renderer->GetName(), major, minor, micro);
        canvas->SetRenderer(renderer);
    });

    auto* antialias = new wxCheckBox(this, wxID_ANY, "Anti-aliasing");
    antialias->SetValue(true);
    antialias->Bind(wxEVT_CHECKBOX,
                    [canvas](wxCommandEvent& event) { canvas->SetAntialias(event.IsChecked()); });
    auto* animate = new wxCheckBox(this, wxID_ANY, "Animate");
    animate->Bind(wxEVT_CHECKBOX,
                  [canvas](wxCommandEvent& event) { canvas->Animate(event.IsChecked()); });

    auto* bar = new wxBoxSizer(wxHORIZONTAL);
    bar->Add(ui::Label(this, "Renderer:"), ui::Cell());
    bar->Add(renderers, ui::Cell());
    bar->Add(antialias, ui::Cell());
    bar->Add(animate, ui::Cell());

    auto* sizer = new wxBoxSizer(wxVERTICAL);
    sizer->Add(bar);
    sizer->Add(canvas, wxSizerFlags(1).Expand().Border(wxLEFT | wxRIGHT | wxBOTTOM));
    SetSizer(sizer);
}

WXSHOWCASE_PAGE(GraphicsContextPage, core::category::kGraphics, 20, "wxGraphicsContext",
                "Anti-aliased vector drawing: Bezier paths, linear and radial gradients, alpha "
                "blending, transformations, layers, clipping and hit testing, with a choice of "
                "rendering back-ends.",
                "wxGraphicsContext", "wxGraphicsRenderer", "wxGraphicsPath", "wxGraphicsMatrix",
                "wxGraphicsGradientStops", "wxGraphicsPenInfo", "wxGraphicsBrush");

}  // namespace
