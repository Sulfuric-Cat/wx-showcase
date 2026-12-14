#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/artprov.h>
#include <wx/colordlg.h>
#include <wx/filedlg.h>
#include <wx/fontdlg.h>
#include <wx/log.h>
#include <wx/richtext/richtextctrl.h>
#include <wx/richtext/richtexthtml.h>
#include <wx/richtext/richtextprint.h>
#include <wx/richtext/richtextstyles.h>
#include <wx/richtext/richtextsymboldlg.h>
#include <wx/richtext/richtextxml.h>
#include <wx/sstream.h>
#include <wx/tglbtn.h>

#include <memory>

namespace {

using namespace wxshowcase;

class RichTextPage : public wxPanel {
public:
    explicit RichTextPage(wxWindow* parent);

private:
    void CreateStyles();
    void WriteDocument();
    void ExportHtml();

    wxRichTextCtrl* m_text = nullptr;
    // Owned by the page; the control and the style list only refer to it.
    std::unique_ptr<wxRichTextStyleSheet> m_styles;
    std::unique_ptr<wxRichTextPrinting> m_printing;
};

RichTextPage::RichTextPage(wxWindow* parent) : wxPanel(parent)
{
    // File formats are handled by plug-in handlers; plain text is built in.
    if (!wxRichTextBuffer::FindHandler(wxRICHTEXT_TYPE_XML))
        wxRichTextBuffer::AddHandler(new wxRichTextXMLHandler);
    if (!wxRichTextBuffer::FindHandler(wxRICHTEXT_TYPE_HTML))
        wxRichTextBuffer::AddHandler(new wxRichTextHTMLHandler);

    m_text = new wxRichTextCtrl(this, wxID_ANY, wxString(), wxDefaultPosition, wxDefaultSize,
                                wxRE_MULTILINE | wxVSCROLL | wxWANTS_CHARS | wxBORDER_THEME);
    CreateStyles();
    m_text->SetStyleSheet(m_styles.get());
    WriteDocument();

    // --- Formatting bar ----------------------------------------------------
    auto* bar = new wxWrapSizer(wxHORIZONTAL, wxREMOVE_LEADING_SPACES);
    const auto addToggle = [&](const wxString& label, const wxFont& font,
                               bool (wxRichTextCtrl::*apply)(),
                               bool (wxRichTextCtrl::*isSet)()) {
        auto* button = new wxToggleButton(this, wxID_ANY, label, wxDefaultPosition, wxDefaultSize,
                                          wxBU_EXACTFIT);
        button->SetFont(font);
        button->Bind(wxEVT_TOGGLEBUTTON, [this, apply](wxCommandEvent&) {
            (m_text->*apply)();
            m_text->SetFocus();
        });
        // The button reflects the formatting at the caret.
        button->Bind(wxEVT_UPDATE_UI, [this, isSet](wxUpdateUIEvent& event) {
            event.Check((m_text->*isSet)());
        });
        bar->Add(button, wxSizerFlags().CentreVertical().Border(wxLEFT));
    };
    addToggle(" B ", GetFont().Bold(), &wxRichTextCtrl::ApplyBoldToSelection,
              &wxRichTextCtrl::IsSelectionBold);
    addToggle(" I ", GetFont().Italic(), &wxRichTextCtrl::ApplyItalicToSelection,
              &wxRichTextCtrl::IsSelectionItalics);
    addToggle(" U ", GetFont().Underlined(), &wxRichTextCtrl::ApplyUnderlineToSelection,
              &wxRichTextCtrl::IsSelectionUnderlined);

    const auto addButton = [&](const wxString& label, std::function<void()> action) {
        auto* button = new wxButton(this, wxID_ANY, label, wxDefaultPosition, wxDefaultSize,
                                    wxBU_EXACTFIT);
        button->Bind(wxEVT_BUTTON, [this, action](wxCommandEvent&) {
            action();
            m_text->SetFocus();
        });
        bar->Add(button, wxSizerFlags().CentreVertical().Border(wxLEFT));
    };
    addButton("Left", [this] { m_text->ApplyAlignmentToSelection(wxTEXT_ALIGNMENT_LEFT); });
    addButton("Centre", [this] { m_text->ApplyAlignmentToSelection(wxTEXT_ALIGNMENT_CENTRE); });
    addButton("Right", [this] { m_text->ApplyAlignmentToSelection(wxTEXT_ALIGNMENT_RIGHT); });
    addButton("Font...", [this] {
        wxFontData data;
        wxRichTextAttr current;
        if (m_text->GetStyle(m_text->GetInsertionPoint(), current))
            data.SetInitialFont(current.GetFont());
        wxFontDialog dialog(this, data);
        if (dialog.ShowModal() != wxID_OK)
            return;
        wxRichTextAttr attr;
        attr.SetFont(dialog.GetFontData().GetChosenFont());
        // Without a selection the style applies to what is typed next.
        if (m_text->HasSelection())
            m_text->SetStyleEx(m_text->GetSelectionRange(), attr,
                               wxRICHTEXT_SETSTYLE_WITH_UNDO | wxRICHTEXT_SETSTYLE_OPTIMIZE |
                                   wxRICHTEXT_SETSTYLE_CHARACTERS_ONLY);
        else
            m_text->SetDefaultStyle(attr);
    });
    addButton("Colour...", [this] {
        wxColourDialog dialog(this);
        if (dialog.ShowModal() != wxID_OK || !m_text->HasSelection())
            return;
        wxRichTextAttr attr;
        attr.SetTextColour(dialog.GetColourData().GetColour());
        m_text->SetStyleEx(m_text->GetSelectionRange(), attr,
                           wxRICHTEXT_SETSTYLE_WITH_UNDO | wxRICHTEXT_SETSTYLE_CHARACTERS_ONLY);
    });
    addButton("Symbol...", [this] {
        const wxString font = m_text->GetFont().GetFaceName();
        wxSymbolPickerDialog dialog("*", wxString(), font, this);
        if (dialog.ShowModal() == wxID_OK && dialog.HasSelection())
            m_text->WriteText(dialog.GetSymbol());
    });
    addButton("Undo", [this] { m_text->Undo(); });
    addButton("Redo", [this] { m_text->Redo(); });
    addButton("Export HTML...", [this] { ExportHtml(); });
    addButton("Save XML...", [this] {
        wxFileDialog dialog(this, "Save the document", wxString(), "document.xml",
                            "wxRichText XML (*.xml)|*.xml", wxFD_SAVE | wxFD_OVERWRITE_PROMPT);
        if (dialog.ShowModal() == wxID_OK && m_text->SaveFile(dialog.GetPath(), wxRICHTEXT_TYPE_XML))
            wxLogMessage("Saved %s", dialog.GetPath());
    });
    addButton("Print preview...", [this] {
        if (!m_printing) {
            m_printing = std::make_unique<wxRichTextPrinting>("wxRichTextCtrl",
                                                              wxGetTopLevelParent(this));
            m_printing->SetFooterText("Page @PAGENUM@ of @PAGESCNT@", wxRICHTEXT_PAGE_ALL,
                                      wxRICHTEXT_PAGE_CENTRE);
        }
        m_printing->PreviewBuffer(m_text->GetBuffer());
    });

    // --- Style list --------------------------------------------------------
    auto* styleList = new wxRichTextStyleListBox(this, wxID_ANY, wxDefaultPosition,
                                                 FromDIP(wxSize(170, -1)));
    styleList->SetStyleSheet(m_styles.get());
    styleList->SetRichTextCtrl(m_text);  // a click applies the style
    styleList->SetStyleType(wxRichTextStyleListBox::wxRICHTEXT_STYLE_ALL);
    styleList->UpdateStyles();

    auto* middle = new wxBoxSizer(wxHORIZONTAL);
    auto* styleColumn = new wxBoxSizer(wxVERTICAL);
    styleColumn->Add(ui::Label(this, "Named styles:"), wxSizerFlags().Border(wxBOTTOM, FromDIP(4)));
    styleColumn->Add(styleList, wxSizerFlags(1).Expand());
    middle->Add(m_text, wxSizerFlags(1).Expand());
    middle->Add(styleColumn, wxSizerFlags().Expand().Border(wxLEFT));

    auto* sizer = new wxBoxSizer(wxVERTICAL);
    sizer->Add(bar, wxSizerFlags().Expand().Border(wxTOP | wxRIGHT));
    sizer->Add(middle, wxSizerFlags(1).Expand().Border());
    SetSizer(sizer);

    m_text->Bind(wxEVT_TEXT_URL, [](wxTextUrlEvent& event) {
        wxLogMessage("wxEVT_TEXT_URL: %s", event.GetString());
    });
}

void RichTextPage::CreateStyles()
{
    m_styles = std::make_unique<wxRichTextStyleSheet>();
    const int baseSize = GetFont().GetPointSize();

    // Paragraph styles carry indentation, spacing and alignment as well.
    auto* heading = new wxRichTextParagraphStyleDefinition("Heading");
    wxRichTextAttr headingAttr;
    headingAttr.SetFontSize(baseSize + 6);
    headingAttr.SetFontWeight(wxFONTWEIGHT_BOLD);
    headingAttr.SetTextColour(wxColour(41, 128, 185));
    headingAttr.SetParagraphSpacingBefore(30);
    headingAttr.SetParagraphSpacingAfter(15);
    heading->SetStyle(headingAttr);
    heading->SetNextStyle("Body");
    m_styles->AddParagraphStyle(heading);

    auto* body = new wxRichTextParagraphStyleDefinition("Body");
    wxRichTextAttr bodyAttr;
    bodyAttr.SetFontSize(baseSize);
    bodyAttr.SetFontWeight(wxFONTWEIGHT_NORMAL);
    bodyAttr.SetParagraphSpacingAfter(12);
    body->SetStyle(bodyAttr);
    m_styles->AddParagraphStyle(body);

    auto* quote = new wxRichTextParagraphStyleDefinition("Quotation");
    wxRichTextAttr quoteAttr;
    quoteAttr.SetFontStyle(wxFONTSTYLE_ITALIC);
    quoteAttr.SetLeftIndent(100);
    quoteAttr.SetRightIndent(100);
    quoteAttr.SetParagraphSpacingAfter(12);
    quote->SetStyle(quoteAttr);
    m_styles->AddParagraphStyle(quote);

    // Character styles only affect the font and the colours.
    auto* code = new wxRichTextCharacterStyleDefinition("Code");
    wxRichTextAttr codeAttr;
    codeAttr.SetFontFaceName(ui::MonospaceFont().GetFaceName());
    codeAttr.SetTextColour(wxColour(192, 57, 43));
    code->SetStyle(codeAttr);
    m_styles->AddCharacterStyle(code);
}

void RichTextPage::WriteDocument()
{
    wxRichTextCtrl& r = *m_text;
    // Building a long document is faster and flicker-free when frozen, and
    // should not end up as one giant undo step.
    r.Freeze();
    r.BeginSuppressUndo();

    // The text is written with Begin.../End... pairs, which format whatever
    // is written between them; the two named paragraph styles are applied
    // to their paragraphs at the end.
    const long headingStart = r.GetInsertionPoint();
    r.WriteText("wxRichTextCtrl");
    const long headingEnd = r.GetInsertionPoint();
    r.Newline();

    r.BeginParagraphSpacing(0, 20);
    r.WriteText("A word processor in a control: text can be ");
    r.BeginBold();
    r.WriteText("bold");
    r.EndBold();
    r.WriteText(", ");
    r.BeginItalic();
    r.WriteText("italic");
    r.EndItalic();
    r.WriteText(", ");
    r.BeginUnderline();
    r.WriteText("underlined");
    r.EndUnderline();
    r.WriteText(", ");
    r.BeginTextColour(wxColour(39, 174, 96));
    r.WriteText("coloured");
    r.EndTextColour();
    r.WriteText(", ");
    r.BeginFontSize(GetFont().GetPointSize() + 5);
    r.WriteText("larger");
    r.EndFontSize();
    r.WriteText(" or in a named character style such as ");
    r.BeginCharacterStyle("Code");
    r.WriteText("Code");
    r.EndCharacterStyle();
    r.WriteText(". Links work too: ");
    r.BeginURL("https://www.wxwidgets.org");
    r.BeginTextColour(wxColour(41, 128, 185));
    r.BeginUnderline();
    r.WriteText("wxwidgets.org");
    r.EndUnderline();
    r.EndTextColour();
    r.EndURL();
    r.WriteText(".");
    r.Newline();

    r.BeginAlignment(wxTEXT_ALIGNMENT_CENTRE);
    r.WriteImage(wxArtProvider::GetBitmap(wxART_HELP_BOOK, wxART_OTHER, FromDIP(wxSize(48, 48))));
    r.LineBreak();
    r.WriteText("A centred paragraph with an image.");
    r.Newline();
    r.EndAlignment();

    r.WriteText("Lists, with bullets:");
    r.Newline();
    r.EndParagraphSpacing();
    // Indents are in tenths of a millimetre: the bullet is at the first
    // value, the text a further second value to the right.
    for (const char* item : {"paragraph and character styles", "images and tables",
                             "undo and redo"}) {
        r.BeginSymbolBullet(L"\u2022", 60, 40);
        r.WriteText(item);
        r.Newline();
        r.EndSymbolBullet();
    }
    r.WriteText("or numbers:");
    r.Newline();
    int number = 1;
    for (const char* item : {"select some text", "press a button of the bar above",
                             "or click a style in the list on the right"}) {
        r.BeginNumberedBullet(number++, 60, 40);
        r.WriteText(item);
        r.Newline();
        r.EndNumberedBullet();
    }

    r.WriteText("A table:");
    r.Newline();
    wxRichTextAttr tableAttr, cellAttr;
    cellAttr.GetTextBoxAttr().GetBorder().SetColour(wxColour(150, 150, 150));
    cellAttr.GetTextBoxAttr().GetBorder().SetWidth(1, wxTEXT_ATTR_UNITS_PIXELS);
    cellAttr.GetTextBoxAttr().GetBorder().SetStyle(wxTEXT_BOX_ATTR_BORDER_SOLID);
    wxTextAttrDimensions& padding = cellAttr.GetTextBoxAttr().GetPadding();
    for (wxTextAttrDimension* side :
         {&padding.GetLeft(), &padding.GetRight(), &padding.GetTop(), &padding.GetBottom()})
        side->SetValue(20, wxTEXT_ATTR_UNITS_TENTHS_MM);
    if (wxRichTextTable* table = r.WriteTable(3, 3, tableAttr, cellAttr)) {
        const char* const cells[3][3] = {{"Format", "Read", "Write"},
                                         {"XML", "yes", "yes"},
                                         {"HTML", "no", "yes"}};
        for (int row = 0; row < 3; ++row) {
            for (int column = 0; column < 3; ++column) {
                r.SetFocusObject(table->GetCell(row, column));
                if (row == 0)
                    r.BeginBold();
                r.WriteText(cells[row][column]);
                if (row == 0)
                    r.EndBold();
            }
        }
        r.SetFocusObject(nullptr);  // back to the main buffer
        r.SetInsertionPointEnd();
    }
    r.Newline();
    const long quoteStart = r.GetInsertionPoint();
    r.WriteText("This last paragraph uses the \"Quotation\" style: indented on both sides, "
                "in italics.");
    const long quoteEnd = r.GetInsertionPoint();
    r.Newline();

    // Applying a paragraph style definition to a selection formats the
    // paragraphs it touches, and remembers the name of the style with them.
    r.SetSelection(headingStart, headingEnd);
    r.ApplyStyle(m_styles->FindParagraphStyle("Heading"));
    r.SetSelection(quoteStart, quoteEnd);
    r.ApplyStyle(m_styles->FindParagraphStyle("Quotation"));
    r.SelectNone();

    r.EndSuppressUndo();
    r.Thaw();
    r.SetInsertionPoint(0);
}

void RichTextPage::ExportHtml()
{
    // Convert in memory first, to report the size, then save on request.
    wxString html;
    wxStringOutputStream stream(&html);
    wxRichTextHTMLHandler handler;
    handler.SetFlags(wxRICHTEXT_HANDLER_SAVE_IMAGES_TO_BASE64);  // images inside the file
    if (!handler.SaveFile(&m_text->GetBuffer(), stream)) {
        wxLogError("The conversion to HTML failed.");
        return;
    }
    wxLogMessage("The document is %zu characters of HTML", html.length());

    wxFileDialog dialog(this, "Export as HTML", wxString(), "document.html",
                        "HTML files (*.html)|*.html", wxFD_SAVE | wxFD_OVERWRITE_PROMPT);
    if (dialog.ShowModal() == wxID_OK && m_text->SaveFile(dialog.GetPath(), wxRICHTEXT_TYPE_HTML))
        wxLogMessage("Saved %s", dialog.GetPath());
}

WXSHOWCASE_PAGE(RichTextPage, core::category::kFrameworks, 40, "Rich text (wxRichTextCtrl)",
                "A rich text editor: character and paragraph formatting, named styles, "
                "lists, images, tables and links, with export to HTML and XML and printing.",
                "wxRichTextCtrl", "wxRichTextAttr", "wxRichTextStyleSheet",
                "wxRichTextStyleListBox", "wxRichTextTable", "wxRichTextHTMLHandler",
                "wxRichTextXMLHandler", "wxRichTextPrinting", "wxSymbolPickerDialog");

}  // namespace
