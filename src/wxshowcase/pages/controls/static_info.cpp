#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/animate.h>
#include <wx/artprov.h>
#include <wx/bannerwindow.h>
#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/collpane.h>
#include <wx/dcmemory.h>
#include <wx/generic/statbmpg.h>
#include <wx/imaggif.h>
#include <wx/infobar.h>
#include <wx/log.h>
#include <wx/mstream.h>
#include <wx/quantize.h>
#include <wx/statbmp.h>
#include <wx/statline.h>

#include <cmath>
#include <vector>

namespace {

using namespace wxshowcase;

// There is no image file to load an animation from, so one is made up: the
// frames are drawn, written to memory as an animated GIF with
// wxGIFHandler::SaveAnimation() and loaded back as a wxAnimation.
wxAnimation MakeSpinnerAnimation(int size, const wxColour& background)
{
    const int frameCount = 12;
    std::vector<wxImage> frames;
    for (int frame = 0; frame < frameCount; ++frame) {
        wxBitmap bitmap(size, size);
        {
            wxMemoryDC dc(bitmap);
            dc.SetBackground(wxBrush(background));
            dc.Clear();
            dc.SetPen(*wxTRANSPARENT_PEN);
            for (int dot = 0; dot < frameCount; ++dot) {
                const double angle = 2.0 * 3.14159265358979 * dot / frameCount;
                const int age = (frame - dot + frameCount) % frameCount;
                const auto level = static_cast<unsigned char>(40 + age * 16);
                dc.SetBrush(wxBrush(wxColour(level, level, 255)));
                dc.DrawCircle(size / 2 + static_cast<int>(std::cos(angle) * size * 0.36),
                              size / 2 + static_cast<int>(std::sin(angle) * size * 0.36),
                              size / 12 + 1);
            }
        }
        // GIF frames have a palette of at most 256 colours.
        wxImage image = bitmap.ConvertToImage();
        wxImage quantized;
        wxQuantize::Quantize(image, quantized);
        frames.push_back(quantized);
    }

    wxMemoryOutputStream out;
    wxGIFHandler gif;
    wxAnimation animation;
    if (gif.SaveAnimation(frames, &out, false, 80)) {
        wxMemoryInputStream in(out);
        animation.Load(in, wxANIMATION_TYPE_GIF);
    }
    return animation;
}

class StaticInfoPage : public ui::DemoPage {
public:
    explicit StaticInfoPage(wxWindow* parent);
};

StaticInfoPage::StaticInfoPage(wxWindow* parent) : DemoPage(parent)
{
    // --- wxInfoBar ---------------------------------------------------------
    // The bar sits at the top of the page and slides in when it has
    // something to say.
    auto* infoBar = new wxInfoBar(this);
    Root()->Add(infoBar, wxSizerFlags().Expand());

    auto* bars = AddSection("wxInfoBar", wxHORIZONTAL);
    const auto addButton = [&](wxStaticBoxSizer* section, const wxString& label,
                               std::function<void()> action) {
        auto* button = new wxButton(Box(section), wxID_ANY, label);
        button->Bind(wxEVT_BUTTON, [action](wxCommandEvent&) { action(); });
        section->Add(button, ui::Cell());
    };
    addButton(bars, "Information", [infoBar] {
        infoBar->RemoveAllButtons();
        infoBar->ShowMessage("A non-modal message that doesn't interrupt the user.",
                             wxICON_INFORMATION);
    });
    addButton(bars, "Warning with buttons", [infoBar] {
        infoBar->RemoveAllButtons();
        infoBar->AddButton(wxID_APPLY, "Reload");
        infoBar->AddButton(wxID_IGNORE, "Ignore");
        // With custom buttons the close button is hidden unless asked for.
        infoBar->ShowCloseButton(wxInfoBar::ShowButton::Yes);
        infoBar->ShowMessage("The file was changed by another program.", wxICON_WARNING);
    });
    addButton(bars, "Error for 3 seconds", [infoBar] {
        infoBar->RemoveAllButtons();
        infoBar->ShowCloseButton(wxInfoBar::ShowButton::Auto);
        // New in 3.4: the bar dismisses itself after the timeout.
        infoBar->ShowMessageFor("This message disappears on its own.", 3, wxICON_ERROR);
    });
    addButton(bars, "Dismiss", [infoBar] { infoBar->Dismiss(); });
    infoBar->Bind(wxEVT_BUTTON, [](wxCommandEvent& event) {
        wxLogMessage("wxInfoBar button %s pressed",
                     event.GetId() == wxID_APPLY ? "Reload" : "Ignore");
        event.Skip();  // the default handler hides the bar
    });

    // --- wxBannerWindow ----------------------------------------------------
    auto* banners = AddSection("wxBannerWindow");
    auto* banner = new wxBannerWindow(Box(banners), wxTOP);
    banner->SetText("A banner with a title",
                    "and a message on a gradient background, typically used at the top of "
                    "dialogs and wizards.");
    banner->SetGradient(wxColour(41, 128, 185), wxColour(109, 213, 250));
    banner->SetForegroundColour(*wxWHITE);
    banners->Add(banner, ui::Fill());

    // --- Bitmaps -----------------------------------------------------------
    auto* bitmaps = AddSection("wxStaticBitmap, wxGenericStaticBitmap and wxAnimationCtrl",
                               wxHORIZONTAL);
    for (const char* id : {wxART_INFORMATION, wxART_QUESTION, wxART_WARNING, wxART_ERROR}) {
        // A wxBitmapBundle lets the control choose the bitmap fitting the
        // DPI of the screen it is shown on.
        bitmaps->Add(new wxStaticBitmap(Box(bitmaps), wxID_ANY,
                                        wxArtProvider::GetBitmapBundle(id, wxART_MESSAGE_BOX)),
                     ui::Cell());
    }
    bitmaps->Add(new wxStaticLine(Box(bitmaps), wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                  wxLI_VERTICAL),
                 ui::Fill());

    auto* scaled = new wxGenericStaticBitmap(
        Box(bitmaps), wxID_ANY,
        wxBitmapBundle::FromSVGFile(ui::DataPath("images/logo.svg"), wxSize(64, 64)),
        wxDefaultPosition, FromDIP(wxSize(130, 64)));
    scaled->SetScaleMode(wxStaticBitmapBase::Scale_AspectFit);
    auto* mode = new wxChoice(Box(bitmaps), wxID_ANY);
    for (const char* name : {"Scale_None", "Scale_Fill", "Scale_AspectFit", "Scale_AspectFill"})
        mode->Append(name);
    mode->SetSelection(2);
    mode->Bind(wxEVT_CHOICE, [scaled](wxCommandEvent& event) {
        scaled->SetScaleMode(static_cast<wxStaticBitmapBase::ScaleMode>(event.GetSelection()));
        scaled->Refresh();
    });
    bitmaps->Add(scaled, ui::Cell());
    bitmaps->Add(mode, ui::Cell());
    bitmaps->Add(new wxStaticLine(Box(bitmaps), wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                  wxLI_VERTICAL),
                 ui::Fill());

    auto* animation = new wxAnimationCtrl(Box(bitmaps), wxID_ANY);
    animation->SetAnimation(
        MakeSpinnerAnimation(FromDIP(48), Box(bitmaps)->GetBackgroundColour()));
    animation->Play();
    auto* playing = new wxCheckBox(Box(bitmaps), wxID_ANY, "Play");
    playing->SetValue(true);
    playing->Bind(wxEVT_CHECKBOX, [animation](wxCommandEvent& event) {
        if (event.IsChecked())
            animation->Play();
        else
            animation->Stop();
    });
    bitmaps->Add(animation, ui::Cell());
    bitmaps->Add(playing, ui::Cell());

    // --- Static boxes and lines -------------------------------------------
    auto* row = new wxBoxSizer(wxHORIZONTAL);
    Root()->Add(row, wxSizerFlags().Expand());

#ifdef wxHAS_WINDOW_LABEL_IN_STATIC_BOX
    // A static box whose label is another control, here a check box that
    // enables the contents.
    auto* enable = new wxCheckBox(this, wxID_ANY, "wxStaticBox with a check box as label");
    auto* labelled = new wxStaticBoxSizer(new wxStaticBox(this, wxID_ANY, enable), wxVERTICAL);
#else
    // Not every port supports a control as the label of a static box (macOS
    // doesn't): there the check box goes inside the box.
    auto* labelled = new wxStaticBoxSizer(wxVERTICAL, this, "wxStaticBox");
    auto* enable = new wxCheckBox(labelled->GetStaticBox(), wxID_ANY, "Enable the options");
    labelled->Add(enable, wxSizerFlags().Border());
#endif
    enable->SetValue(true);
    auto* first = new wxCheckBox(labelled->GetStaticBox(), wxID_ANY, "First option");
    auto* second = new wxCheckBox(labelled->GetStaticBox(), wxID_ANY, "Second option");
    labelled->Add(first, wxSizerFlags().Border());
    labelled->Add(new wxStaticLine(labelled->GetStaticBox()), wxSizerFlags().Expand().Border());
    labelled->Add(second, wxSizerFlags().Border());
    enable->Bind(wxEVT_CHECKBOX, [first, second](wxCommandEvent& event) {
        first->Enable(event.IsChecked());
        second->Enable(event.IsChecked());
    });
    row->Add(labelled, ui::Fill(1));

    // --- wxCollapsiblePane -------------------------------------------------
    auto* collapsible = new wxStaticBoxSizer(wxVERTICAL, this, "wxCollapsiblePane");
    auto* pane = new wxCollapsiblePane(collapsible->GetStaticBox(), wxID_ANY, "Advanced options");
    wxWindow* inside = pane->GetPane();
    auto* insideSizer = new wxBoxSizer(wxVERTICAL);
    insideSizer->Add(new wxCheckBox(inside, wxID_ANY, "Hidden until the pane is expanded"),
                     wxSizerFlags().Border());
    insideSizer->Add(new wxCheckBox(inside, wxID_ANY, "Another rarely needed setting"),
                     wxSizerFlags().Border());
    inside->SetSizer(insideSizer);
    pane->Bind(wxEVT_COLLAPSIBLEPANE_CHANGED, [this](wxCollapsiblePaneEvent& event) {
        wxLogMessage("wxEVT_COLLAPSIBLEPANE_CHANGED: now %s",
                     event.GetCollapsed() ? "collapsed" : "expanded");
        FitInside();  // the page needs a new layout
    });
    collapsible->Add(pane, ui::Fill());
    row->Add(collapsible, ui::Fill(1));
}

WXSHOWCASE_PAGE(StaticInfoPage, core::category::kControls, 60, "Static and informational",
                "Controls that only show something: info bars (with the 3.4 additions), "
                "banners, bitmaps that scale, an animation generated in memory, static boxes "
                "and collapsible panes.",
                "wxInfoBar", "wxBannerWindow", "wxStaticBitmap", "wxGenericStaticBitmap",
                "wxAnimationCtrl", "wxAnimation", "wxGIFHandler", "wxStaticBox", "wxStaticLine",
                "wxCollapsiblePane", "wxBitmapBundle");

}  // namespace
