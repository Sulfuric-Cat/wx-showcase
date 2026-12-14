#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/button.h>
#include <wx/hyperlink.h>
#include <wx/log.h>
#include <wx/menu.h>
#include <wx/srchctrl.h>
#include <wx/textctrl.h>

namespace {

using namespace wxshowcase;

class TextPage : public ui::DemoPage {
public:
    explicit TextPage(wxWindow* parent);

private:
    void FillRichText();
    void UpdatePosition();

    wxTextCtrl* m_rich = nullptr;
    wxStaticText* m_position = nullptr;
};

TextPage::TextPage(wxWindow* parent) : DemoPage(parent)
{
    // --- Single line controls ---------------------------------------------
    auto* single = AddSection("Single line wxTextCtrl");
    auto* grid = new wxFlexGridSizer(4, FromDIP(wxSize(8, 6)));
    grid->AddGrowableCol(1, 1);
    grid->AddGrowableCol(3, 1);
    single->Add(grid, ui::Fill());
    const auto addRow = [&](const wxString& label, wxWindow* control) {
        grid->Add(ui::Label(Box(single), label), wxSizerFlags().CentreVertical());
        grid->Add(control, wxSizerFlags().Expand());
    };

    auto* hint = new wxTextCtrl(Box(single), wxID_ANY);
    hint->SetHint("Shown until something is typed");
    addRow("With a hint:", hint);
    addRow("Password:", new wxTextCtrl(Box(single), wxID_ANY, "secret", wxDefaultPosition,
                                       wxDefaultSize, wxTE_PASSWORD));

    auto* limited = new wxTextCtrl(Box(single), wxID_ANY);
    limited->SetMaxLength(8);
    limited->Bind(wxEVT_TEXT_MAXLEN,
                  [](wxCommandEvent&) { wxLogMessage("wxEVT_TEXT_MAXLEN: 8 characters at most"); });
    addRow("Max 8 characters:", limited);
    addRow("Read-only:", new wxTextCtrl(Box(single), wxID_ANY, "Can be selected and copied",
                                        wxDefaultPosition, wxDefaultSize, wxTE_READONLY));

    auto* enter = new wxTextCtrl(Box(single), wxID_ANY, "Press Enter here", wxDefaultPosition,
                                 wxDefaultSize, wxTE_PROCESS_ENTER);
    enter->Bind(wxEVT_TEXT_ENTER, [enter](wxCommandEvent&) {
        wxLogMessage("wxEVT_TEXT_ENTER: \"%s\"", enter->GetValue());
    });
    addRow("wxTE_PROCESS_ENTER:", enter);
    addRow("Right aligned:", new wxTextCtrl(Box(single), wxID_ANY, "1 234.50", wxDefaultPosition,
                                            wxDefaultSize, wxTE_RIGHT));

    auto* complete = new wxTextCtrl(Box(single), wxID_ANY);
    complete->SetHint("Type a month name");
    wxArrayString months;
    for (int month = 0; month < 12; ++month)
        months.push_back(wxDateTime::GetMonthName(static_cast<wxDateTime::Month>(month)));
    complete->AutoComplete(months);
    addRow("Auto-completion:", complete);
    auto* files = new wxTextCtrl(Box(single), wxID_ANY);
    files->SetHint("Type a path");
    files->AutoCompleteFileNames();
    addRow("File name completion:", files);

    // --- Multi line, styled ------------------------------------------------
    auto* multi = AddSection("Multi-line wxTextCtrl with wxTextAttr styles", wxVERTICAL, 1);
    m_rich = new wxTextCtrl(Box(multi), wxID_ANY, wxString(), wxDefaultPosition,
                            FromDIP(wxSize(-1, 150)), wxTE_MULTILINE | wxTE_RICH2 | wxTE_AUTO_URL);
    FillRichText();
#if wxUSE_SPELLCHECK
    // Native spell checking, where the platform provides it.
    m_rich->EnableProofCheck(wxTextProofOptions::Default());
#endif
    multi->Add(m_rich, ui::Fill(1));

    auto* buttons = new wxBoxSizer(wxHORIZONTAL);
    const auto addButton = [&](const wxString& label, std::function<void()> action) {
        auto* button = new wxButton(Box(multi), wxID_ANY, label, wxDefaultPosition, wxDefaultSize,
                                    wxBU_EXACTFIT);
        button->Bind(wxEVT_BUTTON, [action](wxCommandEvent&) { action(); });
        buttons->Add(button, wxSizerFlags().Border(wxRIGHT, FromDIP(4)));
    };
    addButton("Undo", [this] { m_rich->Undo(); });
    addButton("Redo", [this] { m_rich->Redo(); });
    addButton("Cut", [this] { m_rich->Cut(); });
    addButton("Copy", [this] { m_rich->Copy(); });
    addButton("Paste", [this] { m_rich->Paste(); });
    addButton("Select all", [this] { m_rich->SelectAll(); m_rich->SetFocus(); });
    addButton("Make selection bold", [this] {
        long from = 0, to = 0;
        m_rich->GetSelection(&from, &to);
        wxTextAttr bold;
        bold.SetFontWeight(wxFONTWEIGHT_BOLD);
        m_rich->SetStyle(from, to, bold);
    });
    addButton("Reset", [this] { FillRichText(); });
    m_position = ui::Note(Box(multi), wxString());
    buttons->AddStretchSpacer();
    buttons->Add(m_position, wxSizerFlags().CentreVertical());
    multi->Add(buttons, wxSizerFlags().Expand().Border(wxLEFT | wxRIGHT | wxBOTTOM));

    m_rich->Bind(wxEVT_TEXT_URL, [this](wxTextUrlEvent& event) {
        if (event.GetMouseEvent().LeftUp()) {
            wxLogMessage("wxEVT_TEXT_URL: %s",
                         m_rich->GetRange(event.GetURLStart(), event.GetURLEnd()));
        }
        event.Skip();
    });
    // The caret position is cheapest to track in idle time.
    m_rich->Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent&) { UpdatePosition(); });

    // --- wxSearchCtrl ------------------------------------------------------
    auto* search = AddSection("wxSearchCtrl", wxHORIZONTAL);
    auto* searchCtrl = new wxSearchCtrl(Box(search), wxID_ANY, wxString(), wxDefaultPosition,
                                        FromDIP(wxSize(260, -1)), wxTE_PROCESS_ENTER);
    searchCtrl->SetDescriptiveText("Search with a menu of recent items");
    searchCtrl->ShowCancelButton(true);
    auto* recent = new wxMenu;
    recent->Append(wxID_ANY, "Recent searches")->Enable(false);
    recent->Append(wxID_ANY, "wxSizer");
    recent->Append(wxID_ANY, "wxGraphicsContext");
    searchCtrl->SetMenu(recent);
    searchCtrl->Bind(wxEVT_SEARCH, [](wxCommandEvent& event) {
        wxLogMessage("wxEVT_SEARCH: \"%s\"", event.GetString());
    });
    searchCtrl->Bind(wxEVT_SEARCH_CANCEL, [searchCtrl](wxCommandEvent&) {
        wxLogMessage("wxEVT_SEARCH_CANCEL");
        searchCtrl->Clear();
    });
    search->Add(searchCtrl, ui::Cell());

    // --- Static text and links --------------------------------------------
    auto* statics = AddSection("wxStaticText and wxHyperlinkCtrl");
    auto* markup = new wxStaticText(Box(statics), wxID_ANY, wxString());
    markup->SetLabelMarkup("Markup: <b>bold</b>, <i>italic</i>, <u>underlined</u>, "
                           "<span foreground='#c0392b'>coloured</span>, <big>big</big> and "
                           "<tt>monospaced</tt> text.");
    statics->Add(markup, ui::Fill());

    const wxString longText = "A label that is too long for the room it gets is shortened with "
                              "an ellipsis at the start, in the middle or at the end.";
    for (const long style : {wxST_ELLIPSIZE_START, wxST_ELLIPSIZE_MIDDLE, wxST_ELLIPSIZE_END}) {
        statics->Add(new wxStaticText(Box(statics), wxID_ANY, longText, wxDefaultPosition,
                                      FromDIP(wxSize(330, -1)), style | wxST_NO_AUTORESIZE),
                     wxSizerFlags().Border(wxLEFT | wxRIGHT | wxBOTTOM));
    }
    auto* link = new wxHyperlinkCtrl(Box(statics), wxID_ANY, "wxWidgets documentation",
                                     "https://docs.wxwidgets.org/");
    link->Bind(wxEVT_HYPERLINK, [](wxHyperlinkEvent& event) {
        wxLogMessage("wxEVT_HYPERLINK: %s", event.GetURL());
        event.Skip();  // the default handler opens the browser
    });
    statics->Add(link, wxSizerFlags().Border());
}

void TextPage::FillRichText()
{
    m_rich->Clear();
    m_rich->SetDefaultStyle(wxTextAttr());
    m_rich->AppendText("Text added with the default style, then in ");
    m_rich->SetDefaultStyle(wxTextAttr(*wxRED));
    m_rich->AppendText("red");
    m_rich->SetDefaultStyle(wxTextAttr());
    m_rich->AppendText(", on a ");
    m_rich->SetDefaultStyle(wxTextAttr(*wxBLACK, wxColour(255, 235, 130)));
    m_rich->AppendText("highlighted background");
    m_rich->SetDefaultStyle(wxTextAttr());
    m_rich->AppendText(" and in ");
    wxTextAttr large;
    large.SetFontPointSize(m_rich->GetFont().GetPointSize() + 4);
    large.SetFontStyle(wxFONTSTYLE_ITALIC);
    m_rich->SetDefaultStyle(large);
    m_rich->AppendText("larger italics");
    wxTextAttr normal;
    normal.SetFont(m_rich->GetFont());
    m_rich->SetDefaultStyle(normal);
    m_rich->AppendText(".\nwxTE_AUTO_URL makes https://www.wxwidgets.org clickable.\n"
                       "Thiss sentense containz speling misstakes for the proof checker.\n");
}

void TextPage::UpdatePosition()
{
    long column = 0, line = 0;
    if (!m_rich->PositionToXY(m_rich->GetInsertionPoint(), &column, &line))
        return;
    const wxString text = wxString::Format("Line %ld, column %ld, %d lines", line + 1, column + 1,
                                           m_rich->GetNumberOfLines());
    if (text != m_position->GetLabel()) {
        m_position->SetLabel(text);
        m_position->GetContainingSizer()->Layout();
    }
}

WXSHOWCASE_PAGE(TextPage, core::category::kControls, 20, "Text",
                "Text entry in all its forms: hints, passwords, auto-completion, styled "
                "multi-line text with spell checking, search fields, static text and links.",
                "wxTextCtrl", "wxTextAttr", "wxTextEntry", "wxTextProofOptions", "wxSearchCtrl",
                "wxStaticText", "wxHyperlinkCtrl");

}  // namespace
