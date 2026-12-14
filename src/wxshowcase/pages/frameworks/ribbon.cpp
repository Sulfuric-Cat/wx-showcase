#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/artprov.h>
#include <wx/checkbox.h>
#include <wx/dcmemory.h>
#include <wx/log.h>
#include <wx/menu.h>
#include <wx/ribbon/art.h>
#include <wx/ribbon/bar.h>
#include <wx/ribbon/buttonbar.h>
#include <wx/ribbon/gallery.h>
#include <wx/ribbon/toolbar.h>
#include <wx/settings.h>

namespace {

using namespace wxshowcase;

enum {
    ID_Paste = wxID_HIGHEST + 200,
    ID_Cut,
    ID_Copy,
    ID_Bold,
    ID_Italic,
    ID_Underline,
    ID_AlignLeft,
    ID_AlignCentre,
    ID_AlignRight,
    ID_Zoom,
    ID_FullScreen,
    ID_FirstColour,
};

const wxColour kGalleryColours[] = {
    wxColour(44, 62, 80),  wxColour(192, 57, 43), wxColour(211, 84, 0),  wxColour(243, 156, 18),
    wxColour(39, 174, 96), wxColour(22, 160, 133), wxColour(41, 128, 185), wxColour(142, 68, 173),
};

wxBitmap Swatch(const wxColour& colour, const wxSize& size)
{
    wxBitmap bitmap(size);
    wxMemoryDC dc(bitmap);
    dc.SetBackground(wxBrush(colour));
    dc.Clear();
    return bitmap;
}

class RibbonPage : public wxPanel {
public:
    explicit RibbonPage(wxWindow* parent);

private:
    void BuildHomePage();
    void BuildViewPage();
    void ApplyStyle();

    wxRibbonBar* m_ribbon = nullptr;
    wxRibbonToolBar* m_fontTools = nullptr;
    wxTextCtrl* m_text = nullptr;
    wxColour m_colour = kGalleryColours[0];
};

RibbonPage::RibbonPage(wxWindow* parent) : wxPanel(parent)
{
    m_ribbon = new wxRibbonBar(this, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                               wxRIBBON_BAR_DEFAULT_STYLE | wxRIBBON_BAR_SHOW_PANEL_EXT_BUTTONS |
                                   wxRIBBON_BAR_SHOW_TOGGLE_BUTTON |
                                   wxRIBBON_BAR_SHOW_HELP_BUTTON);
    BuildHomePage();
    BuildViewPage();
    // Nothing is laid out until Realize() is called.
    m_ribbon->Realize();

    m_text = new wxTextCtrl(this, wxID_ANY,
                            "The buttons of the Font panel and the colour gallery of the ribbon "
                            "change the look of this text.\n\n"
                            "Make the window narrower to see the panels collapse one after the "
                            "other, double-click a tab or use the arrow at the right to "
                            "minimise the ribbon.",
                            wxDefaultPosition, wxDefaultSize, wxTE_MULTILINE | wxTE_RICH2);
    ApplyStyle();

    auto* sizer = new wxBoxSizer(wxVERTICAL);
    sizer->Add(m_ribbon, wxSizerFlags().Expand());
    sizer->Add(m_text, wxSizerFlags(1).Expand().Border());
    SetSizer(sizer);

    Bind(wxEVT_RIBBONBUTTONBAR_CLICKED, [](wxRibbonButtonBarEvent& event) {
        wxLogMessage("wxEVT_RIBBONBUTTONBAR_CLICKED: button %d", event.GetId() - ID_Paste);
    });
    // Drop-down and hybrid buttons show a menu, positioned by the event.
    Bind(wxEVT_RIBBONBUTTONBAR_DROPDOWN_CLICKED, [](wxRibbonButtonBarEvent& event) {
        wxMenu menu;
        if (event.GetId() == ID_Paste) {
            menu.Append(wxID_ANY, "Paste as plain text");
            menu.Append(wxID_ANY, "Paste special...");
        } else {
            for (const int zoom : {50, 100, 150, 200})
                menu.Append(wxID_ANY, wxString::Format("%d%%", zoom));
        }
        event.PopupMenu(&menu);
    });
    Bind(wxEVT_RIBBONTOOLBAR_CLICKED, [this](wxRibbonToolBarEvent& event) {
        wxLogMessage("wxEVT_RIBBONTOOLBAR_CLICKED: tool %d", event.GetId() - ID_Bold);
        ApplyStyle();
    });
    Bind(wxEVT_RIBBONGALLERY_SELECTED, [this](wxRibbonGalleryEvent& event) {
        // Each gallery item carries the index of its colour as client data.
        const auto index = reinterpret_cast<wxUIntPtr>(
            event.GetGallery()->GetItemClientData(event.GetGalleryItem()));
        m_colour = kGalleryColours[index];
        ApplyStyle();
        wxLogMessage("wxEVT_RIBBONGALLERY_SELECTED: colour %s",
                     m_colour.GetAsString(wxC2S_HTML_SYNTAX));
    });
    Bind(wxEVT_RIBBONPANEL_EXTBUTTON_ACTIVATED, [](wxRibbonPanelEvent& event) {
        wxLogMessage("wxEVT_RIBBONPANEL_EXTBUTTON_ACTIVATED: the \"%s\" panel wants to show "
                     "its dialog",
                     event.GetPanel()->GetLabel());
    });
    Bind(wxEVT_RIBBONBAR_PAGE_CHANGED, [](wxRibbonBarEvent& event) {
        wxLogMessage("wxEVT_RIBBONBAR_PAGE_CHANGED: \"%s\"", event.GetPage()->GetLabel());
    });
    Bind(wxEVT_RIBBONBAR_TOGGLED, [this](wxRibbonBarEvent&) {
        wxLogMessage("wxEVT_RIBBONBAR_TOGGLED: panels are now %s",
                     m_ribbon->ArePanelsShown() ? "shown" : "hidden");
        Layout();
    });
    Bind(wxEVT_RIBBONBAR_HELP_CLICK,
         [](wxRibbonBarEvent&) { wxLogMessage("wxEVT_RIBBONBAR_HELP_CLICK"); });
}

void RibbonPage::BuildHomePage()
{
    const auto largeIcon = [](const char* id) {
        return wxArtProvider::GetBitmapBundle(id, wxART_OTHER, wxSize(32, 32));
    };
    const auto smallIcon = [](const char* id) {
        return wxArtProvider::GetBitmapBundle(id, wxART_OTHER, wxSize(16, 16));
    };

    auto* home = new wxRibbonPage(m_ribbon, wxID_ANY, "Home");

    // A button bar: large buttons that shrink when space gets tight.
    auto* clipboard = new wxRibbonPanel(home, wxID_ANY, "Clipboard", smallIcon(wxART_PASTE),
                                        wxDefaultPosition, wxDefaultSize,
                                        wxRIBBON_PANEL_DEFAULT_STYLE | wxRIBBON_PANEL_EXT_BUTTON);
    auto* buttons = new wxRibbonButtonBar(clipboard);
    // A hybrid button is a button and a drop-down in one.
    buttons->AddHybridButton(ID_Paste, "Paste", largeIcon(wxART_PASTE), "Paste from the clipboard");
    buttons->AddButton(ID_Cut, "Cut", largeIcon(wxART_CUT), "Cut the selection");
    buttons->AddButton(ID_Copy, "Copy", largeIcon(wxART_COPY), "Copy the selection");

    // A tool bar: small tools in groups.
    auto* font = new wxRibbonPanel(home, wxID_ANY, "Font", smallIcon(wxART_EDIT));
    m_fontTools = new wxRibbonToolBar(font);
    const auto letter = [this](const wxString& text, const wxFont& fontToUse) {
        const wxSize size = FromDIP(wxSize(16, 16));
        wxBitmap bitmap(size);
        wxMemoryDC dc(bitmap);
        dc.SetBackground(*wxWHITE_BRUSH);
        dc.Clear();
        dc.SetFont(fontToUse);
        dc.SetTextForeground(*wxBLACK);
        dc.DrawLabel(text, wxRect(size), wxALIGN_CENTRE);
        dc.SelectObject(wxNullBitmap);
        return wxBitmapBundle(bitmap);
    };
    const wxFont base = GetFont();
    m_fontTools->AddToggleTool(ID_Bold, letter("B", base.Bold()), "Bold");
    m_fontTools->AddToggleTool(ID_Italic, letter("I", base.Italic()), "Italic");
    m_fontTools->AddToggleTool(ID_Underline, letter("U", base.Underlined()), "Underline");
    m_fontTools->AddSeparator();
    m_fontTools->AddTool(ID_AlignLeft, smallIcon(wxART_GO_BACK), "Align left");
    m_fontTools->AddTool(ID_AlignCentre, smallIcon(wxART_MINUS), "Centre");
    m_fontTools->AddTool(ID_AlignRight, smallIcon(wxART_GO_FORWARD), "Align right");
    m_fontTools->SetRows(2, 3);

    // A gallery: a scrollable set of previews to choose from.
    auto* colours = new wxRibbonPanel(home, wxID_ANY, "Text colour", smallIcon(wxART_TIP));
    auto* gallery = new wxRibbonGallery(colours);
    const wxSize swatchSize = FromDIP(wxSize(28, 22));
    for (size_t i = 0; i < WXSIZEOF(kGalleryColours); ++i) {
        gallery->Append(Swatch(kGalleryColours[i], swatchSize), ID_FirstColour + static_cast<int>(i),
                        reinterpret_cast<void*>(static_cast<wxUIntPtr>(i)));
    }
    gallery->SetSelection(gallery->GetItem(0));
}

void RibbonPage::BuildViewPage()
{
    auto* view = new wxRibbonPage(m_ribbon, wxID_ANY, "View");

    auto* zoom = new wxRibbonPanel(view, wxID_ANY, "Zoom");
    auto* buttons = new wxRibbonButtonBar(zoom);
    buttons->AddDropdownButton(ID_Zoom, "Zoom",
                               wxArtProvider::GetBitmapBundle(wxART_FIND, wxART_OTHER,
                                                              wxSize(32, 32)),
                               "Choose a zoom level");
    buttons->AddToggleButton(ID_FullScreen, "Full screen",
                             wxArtProvider::GetBitmapBundle(wxART_FULL_SCREEN, wxART_OTHER,
                                                            wxSize(32, 32)),
                             "A toggle button");

    // Any other control can be put in a panel, with a sizer as usual.
    auto* options = new wxRibbonPanel(view, wxID_ANY, "Ordinary controls");
    auto* sizer = new wxBoxSizer(wxVERTICAL);
    for (const char* label : {"Show the ruler", "Show the grid", "Snap to the grid"})
        sizer->Add(new wxCheckBox(options, wxID_ANY, label), wxSizerFlags().Border(wxALL, 2));
    options->SetSizer(sizer);
}

void RibbonPage::ApplyStyle()
{
    wxFont font = GetFont().Scaled(1.2f);
    if (m_fontTools->GetToolState(ID_Bold))
        font.MakeBold();
    if (m_fontTools->GetToolState(ID_Italic))
        font.MakeItalic();
    if (m_fontTools->GetToolState(ID_Underline))
        font.MakeUnderlined();
    wxTextAttr style(m_colour, wxNullColour, font);
    m_text->SetStyle(0, m_text->GetLastPosition(), style);
    m_text->SetDefaultStyle(style);
}

WXSHOWCASE_PAGE(RibbonPage, core::category::kFrameworks, 20, "Ribbon",
                "A ribbon bar with pages and panels holding button bars (normal, toggle, "
                "drop-down and hybrid buttons), tool bars, a gallery and ordinary controls.",
                "wxRibbonBar", "wxRibbonPage", "wxRibbonPanel", "wxRibbonButtonBar",
                "wxRibbonToolBar", "wxRibbonGallery", "wxRibbonBarEvent",
                "wxRibbonButtonBarEvent", "wxRibbonGalleryEvent");

}  // namespace
