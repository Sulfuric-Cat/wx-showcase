#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/affinematrix2d.h>
#include <wx/artprov.h>
#include <wx/dcbuffer.h>
#include <wx/settings.h>

#include <cmath>

namespace {

using namespace wxshowcase;

const double kPi = 3.14159265358979323846;

// Everything on this page is drawn by one paint handler using the classic
// wxDC API: twelve cells, each showing one group of drawing functions.
class DcCanvas : public wxWindow {
public:
    explicit DcCanvas(wxWindow* parent)
        : wxWindow(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxFULL_REPAINT_ON_RESIZE)
    {
        // Required by wxAutoBufferedPaintDC: we paint the whole window.
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetMinSize(FromDIP(wxSize(600, 420)));
        Bind(wxEVT_PAINT, &DcCanvas::OnPaint, this);
    }

private:
    using Painter = void (DcCanvas::*)(wxDC&, const wxRect&);

    void OnPaint(wxPaintEvent&)
    {
        // Draws into a bitmap first where the platform does not already
        // double-buffer, which avoids flicker.
        wxAutoBufferedPaintDC dc(this);
        m_text = wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT);
        dc.SetBackground(wxBrush(wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOW)));
        dc.Clear();

        static const struct {
            const char* title;
            Painter paint;
        } cells[] = {
            {"Pen styles and widths", &DcCanvas::PaintPens},
            {"Pen caps and joins", &DcCanvas::PaintJoins},
            {"Shapes", &DcCanvas::PaintShapes},
            {"Brush styles", &DcCanvas::PaintBrushes},
            {"Polygons and fill rules", &DcCanvas::PaintPolygons},
            {"Arcs and splines", &DcCanvas::PaintCurves},
            {"Text", &DcCanvas::PaintText},
            {"Gradients", &DcCanvas::PaintGradients},
            {"Clipping", &DcCanvas::PaintClipping},
            {"Bitmaps and scaling", &DcCanvas::PaintBitmaps},
            {"Affine transformations", &DcCanvas::PaintTransforms},
            {"Points and marks", &DcCanvas::PaintPoints},
        };

        const int columns = 4, rows = 3;
        const wxSize client = GetClientSize();
        const int cellWidth = client.x / columns, cellHeight = client.y / rows;
        const int titleHeight = dc.GetCharHeight() + FromDIP(8);
        for (int i = 0; i < columns * rows; ++i) {
            wxRect cell(i % columns * cellWidth, i / columns * cellHeight, cellWidth, cellHeight);
            cell.Deflate(FromDIP(4));

            dc.SetPen(wxPen(wxSystemSettings::GetColour(wxSYS_COLOUR_GRAYTEXT)));
            dc.SetBrush(*wxTRANSPARENT_BRUSH);
            dc.DrawRectangle(cell);
            dc.SetFont(GetFont().Bold());
            dc.SetTextForeground(m_text);
            dc.DrawText(cells[i].title, cell.x + FromDIP(6), cell.y + FromDIP(4));
            dc.SetFont(GetFont());

            wxRect area = cell;
            area.y += titleHeight;
            area.height -= titleHeight;
            area.Deflate(FromDIP(8));
            // Nothing drawn for a cell can spill out of it.
            const wxDCClipper clip(dc, area);
            (this->*cells[i].paint)(dc, area);
        }
    }

    void PaintPens(wxDC& dc, const wxRect& r)
    {
        const wxPenStyle styles[] = {wxPENSTYLE_SOLID, wxPENSTYLE_DOT, wxPENSTYLE_LONG_DASH,
                                     wxPENSTYLE_SHORT_DASH, wxPENSTYLE_DOT_DASH};
        const int step = r.height / 6;
        for (int i = 0; i < 5; ++i) {
            dc.SetPen(wxPen(wxColour(41, 128, 185), i + 1, styles[i]));
            const int y = r.y + step * (i + 1);
            dc.DrawLine(r.x, y, r.GetRight(), y);
        }
    }

    void PaintJoins(wxDC& dc, const wxRect& r)
    {
        const wxPenJoin joins[] = {wxJOIN_MITER, wxJOIN_ROUND, wxJOIN_BEVEL};
        const wxPenCap caps[] = {wxCAP_BUTT, wxCAP_ROUND, wxCAP_PROJECTING};
        const char* const names[] = {"miter + butt", "round + round", "bevel + square"};
        const int width = r.width / 3;
        for (int i = 0; i < 3; ++i) {
            wxPen pen(wxColour(39, 174, 96), FromDIP(10));
            pen.SetJoin(joins[i]);
            pen.SetCap(caps[i]);
            dc.SetPen(pen);
            const int x = r.x + i * width;
            const wxPoint points[] = {{x + width / 6, r.GetBottom() - r.height / 3},
                                      {x + width / 2, r.y + r.height / 6},
                                      {x + width * 5 / 6, r.GetBottom() - r.height / 3}};
            dc.DrawLines(3, points);
            dc.SetFont(GetFont().Smaller().Smaller());
            dc.DrawLabel(names[i], wxRect(x, r.GetBottom() - dc.GetCharHeight(), width,
                                          dc.GetCharHeight()),
                         wxALIGN_CENTRE);
        }
    }

    void PaintShapes(wxDC& dc, const wxRect& r)
    {
        const int w = r.width / 2, h = r.height / 2;
        const int m = FromDIP(6);
        dc.SetPen(wxPen(m_text, FromDIP(2)));
        dc.SetBrush(wxBrush(wxColour(241, 196, 15)));
        dc.DrawRectangle(r.x + m, r.y + m, w - 2 * m, h - 2 * m);
        dc.SetBrush(wxBrush(wxColour(230, 126, 34)));
        dc.DrawRoundedRectangle(r.x + w + m, r.y + m, w - 2 * m, h - 2 * m, FromDIP(12));
        dc.SetBrush(wxBrush(wxColour(231, 76, 60)));
        dc.DrawEllipse(r.x + m, r.y + h + m, w - 2 * m, h - 2 * m);
        dc.SetBrush(wxBrush(wxColour(155, 89, 182)));
        dc.DrawCircle(r.x + w + w / 2, r.y + h + h / 2, wxMin(w, h) / 2 - m);
    }

    void PaintBrushes(wxDC& dc, const wxRect& r)
    {
        const wxBrushStyle styles[] = {wxBRUSHSTYLE_BDIAGONAL_HATCH, wxBRUSHSTYLE_CROSSDIAG_HATCH,
                                       wxBRUSHSTYLE_FDIAGONAL_HATCH, wxBRUSHSTYLE_CROSS_HATCH,
                                       wxBRUSHSTYLE_HORIZONTAL_HATCH,
                                       wxBRUSHSTYLE_VERTICAL_HATCH};
        const int w = r.width / 3, h = r.height / 2;
        dc.SetPen(wxPen(m_text));
        for (int i = 0; i < 6; ++i) {
            dc.SetBrush(wxBrush(wxColour(192, 57, 43), styles[i]));
            wxRect box(r.x + i % 3 * w, r.y + i / 3 * h, w, h);
            box.Deflate(FromDIP(4));
            dc.DrawRectangle(box);
        }
    }

    void PaintPolygons(wxDC& dc, const wxRect& r)
    {
        // The same self-intersecting star with the two fill rules.
        const wxPolygonFillMode modes[] = {wxODDEVEN_RULE, wxWINDING_RULE};
        const char* const names[] = {"wxODDEVEN_RULE", "wxWINDING_RULE"};
        const int w = r.width / 2;
        const int radius = wxMin(w, r.height - dc.GetCharHeight()) / 2 - FromDIP(4);
        dc.SetPen(wxPen(m_text));
        dc.SetBrush(wxBrush(wxColour(26, 188, 156)));
        dc.SetFont(GetFont().Smaller());
        for (int i = 0; i < 2; ++i) {
            wxPoint points[5];
            for (int p = 0; p < 5; ++p) {
                const double angle = -kPi / 2 + p * 4 * kPi / 5;
                points[p] = wxPoint(static_cast<int>(radius * std::cos(angle)),
                                    static_cast<int>(radius * std::sin(angle)));
            }
            dc.DrawPolygon(5, points, r.x + i * w + w / 2, r.y + radius, modes[i]);
            dc.DrawLabel(names[i], wxRect(r.x + i * w, r.GetBottom() - dc.GetCharHeight(), w,
                                          dc.GetCharHeight()),
                         wxALIGN_CENTRE);
        }
    }

    void PaintCurves(wxDC& dc, const wxRect& r)
    {
        const int w = r.width / 2;
        dc.SetPen(wxPen(wxColour(142, 68, 173), FromDIP(2)));
        dc.SetBrush(wxBrush(wxColour(215, 189, 226)));
        // A pie slice: 30 to 300 degrees of an ellipse.
        dc.DrawEllipticArc(r.x, r.y, w - FromDIP(8), r.height / 2, 30, 300);
        // A circular arc is given by its end points and its centre.
        const wxPoint centre(r.x + w / 2, r.y + r.height * 3 / 4);
        const int radius = r.height / 5;
        dc.DrawArc(centre.x + radius, centre.y, centre.x, centre.y - radius, centre.x, centre.y);

        // A spline through control points.
        wxPoint points[6];
        for (int i = 0; i < 6; ++i) {
            points[i] = wxPoint(r.x + w + i * (w - FromDIP(4)) / 5,
                                r.y + (i % 2 ? r.height / 6 : r.height * 5 / 6));
        }
        dc.SetPen(wxPen(wxColour(211, 84, 0), FromDIP(2)));
        dc.DrawSpline(6, points);
        dc.SetPen(wxPen(m_text));
        dc.SetBrush(wxBrush(m_text));
        for (const wxPoint& point : points)
            dc.DrawCircle(point, FromDIP(2));
    }

    void PaintText(wxDC& dc, const wxRect& r)
    {
        dc.SetTextForeground(m_text);
        // Rotated text: the angle is in degrees, counter-clockwise.
        const wxPoint origin(r.x + r.width / 4, r.y + r.height / 2);
        for (int angle = 0; angle < 360; angle += 45)
            dc.DrawRotatedText("   wxDC", origin, angle);

        // Text aligned inside a rectangle, on a background colour.
        const wxRect box(r.x + r.width / 2, r.y, r.width / 2, r.height / 2 - FromDIP(4));
        dc.SetPen(wxPen(wxSystemSettings::GetColour(wxSYS_COLOUR_GRAYTEXT), 1, wxPENSTYLE_DOT));
        dc.SetBrush(*wxTRANSPARENT_BRUSH);
        dc.DrawRectangle(box);
        dc.SetFont(GetFont().Smaller());
        dc.DrawLabel("top left", box, wxALIGN_LEFT | wxALIGN_TOP);
        dc.DrawLabel("centre", box, wxALIGN_CENTRE);
        dc.DrawLabel("bottom right", box, wxALIGN_RIGHT | wxALIGN_BOTTOM);

        // The size of a string is measured before deciding where it goes.
        dc.SetFont(wxFontInfo(GetFont().GetPointSize() + 5).Italic().Family(wxFONTFAMILY_ROMAN));
        const wxString sample = "Measured";
        const wxSize extent = dc.GetTextExtent(sample);
        const wxPoint at(box.x + (box.width - extent.x) / 2, r.GetBottom() - extent.y - FromDIP(6));
        dc.SetBackgroundMode(wxBRUSHSTYLE_SOLID);
        dc.SetTextBackground(wxColour(249, 231, 159));
        dc.SetTextForeground(*wxBLACK);
        dc.DrawText(sample, at);
        dc.SetBackgroundMode(wxBRUSHSTYLE_TRANSPARENT);
        dc.SetPen(*wxRED_PEN);
        dc.DrawRectangle(wxRect(at, extent).Inflate(FromDIP(2)));
    }

    void PaintGradients(wxDC& dc, const wxRect& r)
    {
        const int w = r.width / 3;
        wxRect box(r.x, r.y, w, r.height);
        dc.GradientFillLinear(wxRect(box).Deflate(FromDIP(4)), wxColour(52, 152, 219),
                              wxColour(155, 89, 182), wxEAST);
        box.x += w;
        dc.GradientFillLinear(wxRect(box).Deflate(FromDIP(4)), wxColour(241, 196, 15),
                              wxColour(231, 76, 60), wxSOUTH);
        box.x += w;
        dc.GradientFillConcentric(wxRect(box).Deflate(FromDIP(4)), wxColour(255, 255, 255),
                                  wxColour(39, 174, 96));
    }

    void PaintClipping(wxDC& dc, const wxRect& r)
    {
        // Circles drawn all over the cell, but visible only inside a region
        // made of two overlapping rectangles.
        wxRegion region(wxRect(r.x + r.width / 8, r.y + r.height / 8, r.width / 2, r.height / 2));
        region.Union(wxRect(r.x + r.width * 3 / 8, r.y + r.height * 3 / 8, r.width / 2,
                            r.height / 2));
        {
            const wxDCClipper clip(dc, region);
            dc.SetPen(*wxTRANSPARENT_PEN);
            for (int i = 0; i < 40; ++i) {
                dc.SetBrush(wxBrush(wxColour(static_cast<unsigned char>(40 + i * 5),
                                             static_cast<unsigned char>(200 - i * 3), 180)));
                dc.DrawCircle(r.x + (i * 53) % r.width, r.y + (i * 31) % r.height, FromDIP(14));
            }
        }
        dc.SetPen(wxPen(m_text, 1, wxPENSTYLE_SHORT_DASH));
        dc.SetBrush(*wxTRANSPARENT_BRUSH);
        dc.DrawRectangle(region.GetBox());
    }

    void PaintBitmaps(wxDC& dc, const wxRect& r)
    {
        const wxBitmapBundle bundle = wxArtProvider::GetBitmapBundle(wxART_WARNING,
                                                                     wxART_MESSAGE_BOX);
        // The bundle provides the bitmap that suits the scale of this window.
        const wxBitmap bitmap = bundle.GetBitmapFor(this);
        if (!bitmap.IsOk())
            return;
        dc.DrawBitmap(bitmap, r.x, r.y, true);

        // The user scale applies to everything drawn afterwards.
        const wxSize size = bitmap.GetLogicalSize();
        int x = r.x + size.x + FromDIP(8);
        for (const double scale : {0.5, 1.5, 2.5}) {
            dc.SetUserScale(scale, scale);
            dc.DrawBitmap(bitmap, static_cast<int>(x / scale), static_cast<int>(r.y / scale), true);
            x += static_cast<int>(size.x * scale) + FromDIP(8);
        }
        dc.SetUserScale(1.0, 1.0);
    }

    void PaintTransforms(wxDC& dc, const wxRect& r)
    {
        if (!dc.CanUseTransformMatrix()) {
            dc.DrawLabel("Not supported by this DC", r, wxALIGN_CENTRE);
            return;
        }
        const int size = wxMin(r.width, r.height) / 3;
        dc.SetBrush(*wxTRANSPARENT_BRUSH);
        for (int i = 0; i < 9; ++i) {
            // Each square is rotated a bit more and scaled a bit less.
            wxAffineMatrix2D matrix;
            matrix.Translate(r.x + r.width / 2, r.y + r.height / 2);
            matrix.Rotate(i * kPi / 18);
            matrix.Scale(1.0 - i * 0.09, 1.0 - i * 0.09);
            dc.SetTransformMatrix(matrix);
            dc.SetPen(wxPen(wxColour(static_cast<unsigned char>(30 + i * 25), 100,
                                     static_cast<unsigned char>(220 - i * 20)),
                            FromDIP(2)));
            dc.DrawRectangle(-size, -size, 2 * size, 2 * size);
        }
        dc.ResetTransformMatrix();
    }

    void PaintPoints(wxDC& dc, const wxRect& r)
    {
        // A sine wave plotted point by point.
        dc.SetPen(wxPen(wxColour(192, 57, 43), FromDIP(2)));
        for (int x = 0; x < r.width; x += 3) {
            dc.DrawPoint(r.x + x,
                         r.y + r.height / 4 +
                             static_cast<int>(std::sin(x * 4 * kPi / r.width) * r.height / 5));
        }
        dc.SetPen(wxPen(wxColour(39, 174, 96), FromDIP(3)));
        const int mark = FromDIP(28);
        dc.DrawCheckMark(r.x + FromDIP(8), r.GetBottom() - mark - FromDIP(4), mark, mark);
        dc.SetPen(wxPen(m_text, 1, wxPENSTYLE_DOT));
        dc.CrossHair(r.x + r.width * 2 / 3, r.y + r.height * 3 / 4);
    }

    wxColour m_text;
};

class DcPage : public wxPanel {
public:
    explicit DcPage(wxWindow* parent) : wxPanel(parent)
    {
        auto* sizer = new wxBoxSizer(wxVERTICAL);
        sizer->Add(new DcCanvas(this), wxSizerFlags(1).Expand().Border());
        SetSizer(sizer);
    }
};

WXSHOWCASE_PAGE(DcPage, core::category::kGraphics, 10, "Device contexts (wxDC)",
                "The classic drawing API: pens, brushes, shapes, polygons, curves, text, "
                "gradients, clipping, bitmaps and transformations, painted without flicker.",
                "wxDC", "wxPaintDC", "wxAutoBufferedPaintDC", "wxPen", "wxBrush", "wxDCClipper",
                "wxRegion", "wxAffineMatrix2D", "wxFontInfo");

}  // namespace
