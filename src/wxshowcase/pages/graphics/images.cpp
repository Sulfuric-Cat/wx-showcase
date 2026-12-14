#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/bmpbndl.h>
#include <wx/dcmemory.h>
#include <wx/graphics.h>
#include <wx/image.h>
#include <wx/listctrl.h>
#include <wx/log.h>
#include <wx/mstream.h>
#include <wx/statbmp.h>

#include <memory>

namespace {

using namespace wxshowcase;

// The picture all the operations below are applied to. It is drawn rather
// than loaded so that the page needs no image file.
wxImage MakeLandscape(int width, int height)
{
    wxBitmap bitmap(width, height);
    {
        wxMemoryDC dc(bitmap);
        const std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
        const double w = width, h = height;
        gc->SetPen(*wxTRANSPARENT_PEN);
        gc->SetBrush(gc->CreateLinearGradientBrush(0, 0, 0, h, wxColour(30, 90, 180),
                                                   wxColour(250, 200, 150)));
        gc->DrawRectangle(0, 0, w, h);
        gc->SetBrush(gc->CreateRadialGradientBrush(w * 0.72, h * 0.3, w * 0.72, h * 0.3, h * 0.3,
                                                   wxColour(255, 250, 200),
                                                   wxColour(255, 180, 60, 0)));
        gc->DrawEllipse(w * 0.72 - h * 0.3, 0, h * 0.6, h * 0.6);
        const wxColour hills[] = {wxColour(60, 120, 90), wxColour(40, 95, 70),
                                  wxColour(25, 70, 50)};
        for (int i = 0; i < 3; ++i) {
            wxGraphicsPath path = gc->CreatePath();
            const double base = h * (0.55 + i * 0.13);
            path.MoveToPoint(0, h);
            path.AddLineToPoint(0, base);
            path.AddCurveToPoint(w * 0.25, base - h * (0.25 - i * 0.05), w * 0.45,
                                 base + h * 0.12, w * (0.6 + i * 0.1), base - h * 0.05);
            path.AddCurveToPoint(w * 0.8, base - h * 0.15, w * 0.9, base, w, base - h * 0.08);
            path.AddLineToPoint(w, h);
            path.CloseSubpath();
            gc->SetBrush(wxBrush(hills[i]));
            gc->FillPath(path);
        }
        gc->SetFont(wxFontInfo(height / 9).Bold(), *wxWHITE);
        gc->DrawText("wxImage", w * 0.06, h * 0.08);
    }
    return bitmap.ConvertToImage();
}

class ImagesPage : public ui::DemoPage {
public:
    explicit ImagesPage(wxWindow* parent);

private:
    void AddThumbnail(wxSizer* sizer, wxWindow* parent, const wxString& caption,
                      const wxImage& image);
};

ImagesPage::ImagesPage(wxWindow* parent) : DemoPage(parent)
{
    // Image sizes are in pixels: use physical, not DPI-independent, units.
    const wxSize size = FromDIP(wxSize(168, 112));
    const wxImage original = MakeLandscape(size.x, size.y);

    // --- Operations --------------------------------------------------------
    auto* operations = AddSection("wxImage operations");
    auto* gallery = new wxWrapSizer(wxHORIZONTAL, wxREMOVE_LEADING_SPACES);
    operations->Add(gallery, wxSizerFlags().Expand());
    wxWindow* box = Box(operations);

    AddThumbnail(gallery, box, "Original", original);
    AddThumbnail(gallery, box, "ConvertToGreyscale()", original.ConvertToGreyscale());
    AddThumbnail(gallery, box, "ConvertToDisabled()", original.ConvertToDisabled());
    AddThumbnail(gallery, box, "ConvertToMono(60, 120, 90)", original.ConvertToMono(60, 120, 90));
    AddThumbnail(gallery, box, "Blur(4)", original.Blur(4));
    AddThumbnail(gallery, box, "Mirror()", original.Mirror());
    AddThumbnail(gallery, box, "Mirror(false)", original.Mirror(false));

    wxImage hue = original.Copy();
    hue.RotateHue(0.33);
    AddThumbnail(gallery, box, "RotateHue(0.33)", hue);
    wxImage saturated = original.Copy();
    saturated.ChangeSaturation(-0.7);
    AddThumbnail(gallery, box, "ChangeSaturation(-0.7)", saturated);
    wxImage brighter = original.Copy();
    brighter.ChangeBrightness(0.35);
    AddThumbnail(gallery, box, "ChangeBrightness(0.35)", brighter);

    // A free rotation leaves the corners transparent when the image has an
    // alpha channel.
    wxImage withAlpha = original.Copy();
    withAlpha.InitAlpha();
    const wxImage rotated = withAlpha.Rotate(0.35, wxPoint(size.x / 2, size.y / 2));
    AddThumbnail(gallery, box, "Rotate(0.35 rad)", rotated.Scale(size.x, size.y,
                                                                 wxIMAGE_QUALITY_BILINEAR));
    AddThumbnail(gallery, box, "Rotate90() + Rotate180()",
                 original.Rotate90().Rotate180().Scale(size.y * size.y / size.x, size.y,
                                                       wxIMAGE_QUALITY_HIGH)
                     .Size(size, wxPoint((size.x - size.y * size.y / size.x) / 2, 0), 64, 64,
                           64));
    AddThumbnail(gallery, box, "GetSubImage() + Scale()",
                 original.GetSubImage(wxRect(size.x / 2, 0, size.x / 2, size.y / 2))
                     .Scale(size.x, size.y, wxIMAGE_QUALITY_BICUBIC));

    // The alpha channel can be changed pixel by pixel.
    wxImage faded = original.Copy();
    faded.InitAlpha();
    for (int y = 0; y < size.y; ++y) {
        for (int x = 0; x < size.x; ++x)
            faded.SetAlpha(x, y, static_cast<unsigned char>(255 * x / size.x));
    }
    AddThumbnail(gallery, box, "SetAlpha(): fading in", faded);

    // --- Scaling quality ---------------------------------------------------
    auto* scaling = AddSection("Scaling a 28 x 19 pixel image by 6 with each wxImageResizeQuality");
    auto* scaled = new wxWrapSizer(wxHORIZONTAL, wxREMOVE_LEADING_SPACES);
    scaling->Add(scaled, wxSizerFlags().Expand());
    const wxImage tiny = original.Scale(size.x / 6, size.y / 6, wxIMAGE_QUALITY_BOX_AVERAGE);
    const std::pair<const char*, wxImageResizeQuality> qualities[] = {
        {"wxIMAGE_QUALITY_NEAREST", wxIMAGE_QUALITY_NEAREST},
        {"wxIMAGE_QUALITY_BILINEAR", wxIMAGE_QUALITY_BILINEAR},
        {"wxIMAGE_QUALITY_BICUBIC", wxIMAGE_QUALITY_BICUBIC},
        {"wxIMAGE_QUALITY_BOX_AVERAGE", wxIMAGE_QUALITY_BOX_AVERAGE},
    };
    for (const auto& [name, quality] : qualities)
        AddThumbnail(scaled, Box(scaling), name, tiny.Scale(size.x, size.y, quality));

    // --- wxBitmapBundle ----------------------------------------------------
    auto* bundles = AddSection("wxBitmapBundle: one SVG file rendered at any size", wxHORIZONTAL);
    const wxBitmapBundle logo = wxBitmapBundle::FromSVGFile(ui::DataPath("images/logo.svg"),
                                                            wxSize(32, 32));
    if (logo.IsOk()) {
        for (const int dip : {16, 24, 32, 48, 64, 96}) {
            auto* column = new wxBoxSizer(wxVERTICAL);
            const wxSize pixels = FromDIP(wxSize(dip, dip));
            column->Add(new wxStaticBitmap(Box(bundles), wxID_ANY, logo.GetBitmap(pixels)),
                        wxSizerFlags().Centre());
            column->Add(ui::Note(Box(bundles), wxString::Format("%d px", pixels.x)),
                        wxSizerFlags().Centre().Border(wxTOP, FromDIP(4)));
            bundles->Add(column, wxSizerFlags().Bottom().Border());
        }
    } else {
        bundles->Add(ui::Note(Box(bundles), "data/images/logo.svg was not found."), ui::Cell());
    }

    // --- File formats ------------------------------------------------------
    auto* formats = AddSection("Image handlers of this build, and the size of the picture above "
                               "in each format");
    auto* list = new wxListView(Box(formats), wxID_ANY, wxDefaultPosition,
                                FromDIP(wxSize(-1, 230)), wxLC_REPORT);
    list->AppendColumn("Handler", wxLIST_FORMAT_LEFT, FromDIP(150));
    list->AppendColumn("Extensions", wxLIST_FORMAT_LEFT, FromDIP(130));
    list->AppendColumn("MIME type", wxLIST_FORMAT_LEFT, FromDIP(150));
    list->AppendColumn("Encoded size", wxLIST_FORMAT_RIGHT, FromDIP(110));
    list->AppendColumn("Reads back", wxLIST_FORMAT_LEFT, FromDIP(90));

    for (wxList::compatibility_iterator node = wxImage::GetHandlers().GetFirst(); node;
         node = node->GetNext()) {
        auto* handler = static_cast<wxImageHandler*>(node->GetData());
        const long row = list->InsertItem(list->GetItemCount(), handler->GetName());
        wxString extensions = handler->GetExtension();
        for (const wxString& alternative : handler->GetAltExtensions())
            extensions += ", " + alternative;
        list->SetItem(row, 1, extensions);
        list->SetItem(row, 2, handler->GetMimeType());

        // Save to memory, quietly: not every handler can write.
        wxImage copy = original.Copy();
        copy.SetOption(wxIMAGE_OPTION_QUALITY, 85);  // used by JPEG and WebP
        wxMemoryOutputStream out;
        const wxLogNull noLog;
        if (copy.SaveFile(out, handler->GetType())) {
            list->SetItem(row, 3, wxString::Format("%zu bytes", out.GetSize()));
            wxMemoryInputStream in(out);
            wxImage loaded;
            list->SetItem(row, 4, loaded.LoadFile(in, handler->GetType()) &&
                                          loaded.GetSize() == original.GetSize()
                                      ? "yes"
                                      : "no");
        } else {
            list->SetItem(row, 3, "read only");
        }
    }
    formats->Add(list, ui::Fill());
}

void ImagesPage::AddThumbnail(wxSizer* sizer, wxWindow* parent, const wxString& caption,
                              const wxImage& image)
{
    auto* column = new wxBoxSizer(wxVERTICAL);
    column->Add(new wxStaticBitmap(parent, wxID_ANY, wxBitmap(image)));
    auto* label = ui::Note(parent, caption);
    label->SetFont(label->GetFont().Smaller());
    column->Add(label, wxSizerFlags().Border(wxTOP, FromDIP(2)));
    sizer->Add(column, wxSizerFlags().Border());
}

WXSHOWCASE_PAGE(ImagesPage, core::category::kGraphics, 30, "Images and bitmaps",
                "Platform-independent image manipulation (colours, blur, rotation, scaling "
                "qualities, alpha), the image file formats of this build, and resolution "
                "independent bitmaps from SVG.",
                "wxImage", "wxImageHandler", "wxBitmap", "wxBitmapBundle", "wxStaticBitmap",
                "wxMemoryOutputStream");

}  // namespace
