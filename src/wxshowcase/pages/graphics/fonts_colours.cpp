#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/checkbox.h>
#include <wx/dc.h>
#include <wx/dcclient.h>
#include <wx/fontenum.h>
#include <wx/gdicmn.h>
#include <wx/listbox.h>
#include <wx/log.h>
#include <wx/settings.h>
#include <wx/spinctrl.h>
#include <wx/vlbox.h>

#include <algorithm>
#include <vector>

namespace {

using namespace wxshowcase;

// The named colours of wxColourDatabase, each drawn with a swatch.
class ColourList : public wxVListBox {
public:
    explicit ColourList(wxWindow* parent)
        : wxVListBox(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_THEME)
    {
        // New in 3.3: the database can list its contents, which follow the
        // CSS colour names by default.
        const wxVector<wxString> names = wxTheColourDatabase->GetAllNames();
        m_names.assign(names.begin(), names.end());
        std::sort(m_names.begin(), m_names.end());
        SetItemCount(m_names.size());
        SetSelection(0);
    }

    wxString GetColourName(size_t n) const { return m_names[n]; }
    wxColour GetColour(size_t n) const { return wxTheColourDatabase->Find(m_names[n]); }

protected:
    wxCoord OnMeasureItem(size_t) const override { return GetCharHeight() + FromDIP(10); }

    void OnDrawItem(wxDC& dc, const wxRect& rect, size_t n) const override
    {
        const wxColour colour = GetColour(n);
        wxRect swatch(rect.x + FromDIP(4), rect.y + FromDIP(3), FromDIP(44),
                      rect.height - FromDIP(6));
        dc.SetPen(wxPen(wxSystemSettings::GetColour(wxSYS_COLOUR_GRAYTEXT)));
        dc.SetBrush(wxBrush(colour));
        dc.DrawRectangle(swatch);

        dc.SetFont(GetFont());
        dc.SetTextForeground(wxSystemSettings::GetColour(
            IsSelected(n) ? wxSYS_COLOUR_HIGHLIGHTTEXT : wxSYS_COLOUR_WINDOWTEXT));
        const int y = rect.y + (rect.height - dc.GetCharHeight()) / 2;
        dc.DrawText(m_names[n], swatch.GetRight() + FromDIP(8), y);
        const wxString hex = colour.GetAsString(wxC2S_HTML_SYNTAX);
        dc.DrawText(hex, rect.GetRight() - dc.GetTextExtent(hex).x - FromDIP(8), y);
    }

private:
    std::vector<wxString> m_names;
};

// Shows a colour in several lightness variants.
class LightnessStrip : public wxWindow {
public:
    explicit LightnessStrip(wxWindow* parent)
        : wxWindow(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxFULL_REPAINT_ON_RESIZE)
    {
        SetMinSize(FromDIP(wxSize(-1, 40)));
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            wxPaintDC dc(this);
            const wxSize size = GetClientSize();
            const int steps = 11;
            dc.SetPen(*wxTRANSPARENT_PEN);
            for (int i = 0; i < steps; ++i) {
                // 100 leaves the colour unchanged, 0 is black, 200 is white.
                const int lightness = 40 + i * 12;
                const wxColour colour = m_colour.ChangeLightness(lightness);
                const wxRect cell(i * size.x / steps, 0, size.x / steps + 1, size.y);
                dc.SetBrush(wxBrush(colour));
                dc.DrawRectangle(cell);
                // Black or white text, whichever contrasts better.
                dc.SetTextForeground(colour.GetLuminance() > 0.5 ? *wxBLACK : *wxWHITE);
                dc.SetFont(GetFont().Smaller());
                dc.DrawLabel(wxString::Format("%d", lightness), cell, wxALIGN_CENTRE);
            }
        });
    }

    void SetColour(const wxColour& colour)
    {
        m_colour = colour;
        Refresh();
    }

private:
    wxColour m_colour = *wxBLUE;
};

class FontsColoursPage : public wxPanel {
public:
    explicit FontsColoursPage(wxWindow* parent);

private:
    void FillFaces();
    void UpdateFont();

    wxListBox* m_faces = nullptr;
    wxCheckBox* m_fixedOnly = nullptr;
    wxSpinCtrl* m_size = nullptr;
    wxCheckBox* m_styles[4] = {};
    wxStaticText* m_preview = nullptr;
    wxStaticText* m_info = nullptr;
};

FontsColoursPage::FontsColoursPage(wxWindow* parent) : wxPanel(parent)
{
    // --- Fonts -------------------------------------------------------------
    auto* fonts = new wxStaticBoxSizer(wxVERTICAL, this, "wxFontEnumerator and wxFont");
    wxWindow* box = fonts->GetStaticBox();
    m_faces = new wxListBox(box, wxID_ANY);
    m_fixedOnly = new wxCheckBox(box, wxID_ANY, "Fixed-pitch fonts only");
    m_size = new wxSpinCtrl(box, wxID_ANY, wxString(), wxDefaultPosition, wxDefaultSize,
                            wxSP_ARROW_KEYS, 6, 72, 16);
    auto* options = new wxWrapSizer(wxHORIZONTAL, wxREMOVE_LEADING_SPACES);
    options->Add(ui::Label(box, "Size:"), wxSizerFlags().CentreVertical().Border(wxRIGHT));
    options->Add(m_size, wxSizerFlags().CentreVertical().Border(wxRIGHT));
    const char* const styleNames[] = {"Bold", "Italic", "Underlined", "Strike-through"};
    for (int i = 0; i < 4; ++i) {
        m_styles[i] = new wxCheckBox(box, wxID_ANY, styleNames[i]);
        options->Add(m_styles[i], wxSizerFlags().CentreVertical().Border(wxRIGHT));
    }
    m_preview = new wxStaticText(box, wxID_ANY,
                                 L"The quick brown fox jumps over the lazy dog\n"
                                 L"0123456789  \u00e9\u00e8\u00fc\u00f1  \u03b1\u03b2\u03b3  "
                                 L"\u0416\u0437\u0438",
                                 wxDefaultPosition, FromDIP(wxSize(-1, 110)),
                                 wxST_NO_AUTORESIZE);
    m_info = ui::Note(box, wxString());

    fonts->Add(m_fixedOnly, wxSizerFlags().Border());
    fonts->Add(m_faces, ui::Fill(1));
    fonts->Add(options, wxSizerFlags().Expand().Border(wxLEFT | wxRIGHT));
    fonts->Add(m_preview, ui::Fill());
    fonts->Add(m_info, wxSizerFlags().Expand().Border(wxLEFT | wxRIGHT | wxBOTTOM));

    m_fixedOnly->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent&) { FillFaces(); });
    m_faces->Bind(wxEVT_LISTBOX, [this](wxCommandEvent&) { UpdateFont(); });
    m_size->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) { UpdateFont(); });
    for (wxCheckBox* style : m_styles)
        style->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent&) { UpdateFont(); });

    // --- Colours -----------------------------------------------------------
    auto* colours = new wxStaticBoxSizer(wxVERTICAL, this, "wxColourDatabase and wxColour");
    wxWindow* colourBox = colours->GetStaticBox();
    auto* list = new ColourList(colourBox);
    auto* strip = new LightnessStrip(colourBox);
    auto* details = ui::Note(colourBox, wxString());
    colours->Add(list, ui::Fill(1));
    colours->Add(ui::Label(colourBox, "wxColour::ChangeLightness():"),
                 wxSizerFlags().Border(wxLEFT | wxRIGHT));
    colours->Add(strip, ui::Fill());
    colours->Add(details, wxSizerFlags().Expand().Border(wxLEFT | wxRIGHT | wxBOTTOM));

    const auto showColour = [list, strip, details](size_t n) {
        const wxColour colour = list->GetColour(n);
        strip->SetColour(colour);
        details->SetLabel(wxString::Format(
            "%s  |  %s  |  luminance %.2f", colour.GetAsString(wxC2S_CSS_SYNTAX),
            colour.GetAsString(wxC2S_HTML_SYNTAX), colour.GetLuminance()));
    };
    list->Bind(wxEVT_LISTBOX, [list, showColour](wxCommandEvent& event) {
        const auto n = static_cast<size_t>(event.GetInt());
        showColour(n);
        wxLogMessage("Colour \"%s\"", list->GetColourName(n));
    });
    showColour(0);

    auto* sizer = new wxBoxSizer(wxHORIZONTAL);
    sizer->Add(fonts, ui::Fill(3));
    sizer->Add(colours, ui::Fill(2));
    SetSizer(sizer);

    FillFaces();
}

void FontsColoursPage::FillFaces()
{
    wxArrayString faces = wxFontEnumerator::GetFacenames(wxFONTENCODING_SYSTEM,
                                                         m_fixedOnly->GetValue());
    faces.Sort();
    m_faces->Set(faces);
    // Start with the face of the default GUI font when it is in the list.
    const int current = m_faces->FindString(GetFont().GetFaceName());
    if (!faces.empty())
        m_faces->SetSelection(current == wxNOT_FOUND ? 0 : current);
    UpdateFont();
}

void FontsColoursPage::UpdateFont()
{
    // wxFontInfo describes a font with named, chainable attributes.
    wxFontInfo info(m_size->GetValue());
    if (m_faces->GetSelection() != wxNOT_FOUND)
        info.FaceName(m_faces->GetStringSelection());
    info.Bold(m_styles[0]->GetValue())
        .Italic(m_styles[1]->GetValue())
        .Underlined(m_styles[2]->GetValue())
        .Strikethrough(m_styles[3]->GetValue());
    const wxFont font(info);
    if (!font.IsOk())
        return;

    m_preview->SetFont(font);
    m_preview->Refresh();
    m_info->SetLabel(wxString::Format("%s  |  %s  |  %d faces listed", font.GetNativeFontInfoDesc(),
                                      font.IsFixedWidth() ? "fixed pitch" : "proportional",
                                      static_cast<int>(m_faces->GetCount())));
}

WXSHOWCASE_PAGE(FontsColoursPage, core::category::kGraphics, 60, "Fonts and colours",
                "The fonts installed on the system with a preview of any face, size and "
                "style, and the database of named colours with colour arithmetic.",
                "wxFont", "wxFontInfo", "wxFontEnumerator", "wxColour", "wxColourDatabase",
                "wxVListBox");

}  // namespace
