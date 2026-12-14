#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/base64.h>
#include <wx/checkbox.h>
#include <wx/log.h>
#include <wx/numformatter.h>
#include <wx/regex.h>
#include <wx/strconv.h>
#include <wx/tokenzr.h>
#include <wx/uilocale.h>
#include <wx/uri.h>

#include <string>

namespace {

using namespace wxshowcase;

wxString HexDump(const char* bytes, size_t length, size_t limit = 24)
{
    wxString dump;
    for (size_t i = 0; i < length && i < limit; ++i)
        dump += wxString::Format("%02X ", static_cast<unsigned char>(bytes[i]));
    if (length > limit)
        dump += "...";
    return dump;
}

class StringsPage : public wxPanel {
public:
    explicit StringsPage(wxWindow* parent);

private:
    void Analyse();
    void RunRegex();

    wxTextCtrl* m_input = nullptr;
    wxTextCtrl* m_analysis = nullptr;
    wxTextCtrl* m_pattern = nullptr;
    wxTextCtrl* m_replacement = nullptr;
    wxTextCtrl* m_subject = nullptr;
    wxTextCtrl* m_matches = nullptr;
    wxCheckBox* m_ignoreCase = nullptr;
};

StringsPage::StringsPage(wxWindow* parent) : wxPanel(parent)
{
    // --- wxString ----------------------------------------------------------
    auto* strings = new wxStaticBoxSizer(wxVERTICAL, this, "wxString: type a text to analyse");
    wxWindow* box = strings->GetStaticBox();
    // Wide literals with \u escapes are independent of the source encoding.
    m_input = new wxTextCtrl(box, wxID_ANY,
                             L"  Gr\u00fc\u00dfe aus K\u00f6ln, \u4f60\u597d 12.5 \U0001F600  ");
    m_analysis = ui::NewOutput(box, 14);
    strings->Add(m_input, ui::Fill());
    strings->Add(m_analysis, ui::Fill(1));
    m_input->Bind(wxEVT_TEXT, [this](wxCommandEvent&) { Analyse(); });

    // --- wxRegEx -----------------------------------------------------------
    auto* regex = new wxStaticBoxSizer(wxVERTICAL, this, "wxRegEx: a regular expression tester");
    wxWindow* regexBox = regex->GetStaticBox();
    auto* grid = new wxFlexGridSizer(2, FromDIP(wxSize(8, 4)));
    grid->AddGrowableCol(1, 1);
    m_pattern = new wxTextCtrl(regexBox, wxID_ANY, R"((\w+)@(\w+)\.(com|org))");
    m_pattern->SetFont(ui::MonospaceFont());
    m_replacement = new wxTextCtrl(regexBox, wxID_ANY, R"(\1 at \2)");
    m_replacement->SetFont(ui::MonospaceFont());
    m_ignoreCase = new wxCheckBox(regexBox, wxID_ANY, "Ignore case (wxRE_ICASE)");
    grid->Add(ui::Label(regexBox, "Pattern:"), wxSizerFlags().CentreVertical());
    grid->Add(m_pattern, wxSizerFlags().Expand());
    grid->Add(ui::Label(regexBox, "Replace with:"), wxSizerFlags().CentreVertical());
    grid->Add(m_replacement, wxSizerFlags().Expand());
    grid->AddSpacer(0);
    grid->Add(m_ignoreCase);

    m_subject = new wxTextCtrl(regexBox, wxID_ANY,
                               "Write to Ada@Example.org or linus@kernel.org,\n"
                               "but not to nobody@nowhere.net.",
                               wxDefaultPosition, FromDIP(wxSize(-1, 70)), wxTE_MULTILINE);
    m_matches = ui::NewOutput(regexBox, 8);
    regex->Add(grid, ui::Fill());
    regex->Add(m_subject, wxSizerFlags().Expand().Border(wxLEFT | wxRIGHT));
    regex->Add(m_matches, ui::Fill(1));

    for (wxTextCtrl* control : {m_pattern, m_replacement, m_subject})
        control->Bind(wxEVT_TEXT, [this](wxCommandEvent&) { RunRegex(); });
    m_ignoreCase->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent&) { RunRegex(); });

    auto* sizer = new wxBoxSizer(wxHORIZONTAL);
    sizer->Add(strings, ui::Fill(1));
    sizer->Add(regex, ui::Fill(1));
    SetSizer(sizer);

    Analyse();
    RunRegex();
}

void StringsPage::Analyse()
{
    const wxString text = m_input->GetValue();
    wxString out;
    const auto line = [&out](const char* label, const wxString& value) {
        out += wxString::Format("%-22s %s\n", label, value);
    };

    wxString trimmed = text;
    trimmed.Trim().Trim(false);  // right, then left
    line("Trim()", "\"" + trimmed + "\"");
    line("length()", wxString::Format("%zu characters", trimmed.length()));
    line("Upper() / Lower()", trimmed.Upper() + " / " + trimmed.Lower());
    line("BeforeFirst(',')", trimmed.BeforeFirst(','));
    line("AfterLast(' ')", trimmed.AfterLast(' '));
    line("Contains(\"aus\")", trimmed.Contains("aus") ? "true" : "false");

    // Splitting.
    wxString words;
    wxStringTokenizer tokens(trimmed, " ,", wxTOKEN_STRTOK);
    const size_t count = tokens.CountTokens();
    while (tokens.HasMoreTokens())
        words += "[" + tokens.GetNextToken() + "] ";
    line("wxStringTokenizer", wxString::Format("%zu tokens: %s", count, words));

    // Numbers: conversions that do not depend on the user's locale...
    double number = 0;
    for (const wxString& word : wxSplit(trimmed, ' ')) {
        if (word.ToCDouble(&number)) {
            line("ToCDouble()", wxString::Format("\"%s\" -> %g", word, number));
            // ... and formatting that follows it.
            line("wxNumberFormatter",
                 wxNumberFormatter::ToString(number * 123456.789, 2,
                                             wxNumberFormatter::Style_WithThousandsSep));
            break;
        }
    }

    // Characters and encodings.
    wxString codePoints;
    for (const wxUniChar ch : trimmed.Left(8))
        codePoints += wxString::Format("U+%04X ", static_cast<unsigned>(ch.GetValue()));
    line("code points", codePoints + (trimmed.length() > 8 ? "..." : ""));

    // mb_str() and utf8_str() return a view of a buffer inside the string
    // which the next conversion reuses: copy what has to be kept.
    const auto encode = [&trimmed](const wxMBConv& conv) {
        const wxScopedCharBuffer buffer = trimmed.mb_str(conv);
        return std::string(buffer.data(), buffer.length());
    };
    const std::string utf8 = trimmed.utf8_string();
    line("UTF-8", wxString::Format("%zu bytes: %s", utf8.length(),
                                   HexDump(utf8.data(), utf8.length())));
    const std::string utf16 = encode(wxMBConvUTF16LE());
    line("UTF-16LE", wxString::Format("%zu bytes: %s", utf16.length(),
                                      HexDump(utf16.data(), utf16.length())));
    // Characters that an encoding cannot represent make the conversion fail.
    const std::string latin1 = encode(wxCSConv(wxFONTENCODING_ISO8859_1));
    line("ISO 8859-1", latin1.empty() ? wxString("not representable in this encoding")
                                      : wxString::Format("%zu bytes", latin1.length()));
    line("IsAscii()", trimmed.IsAscii() ? "true" : "false");

    // Transport encodings.
    const wxString base64 = wxBase64Encode(utf8.data(), utf8.length());
    line("wxBase64Encode()", base64);
    const wxMemoryBuffer decoded = wxBase64Decode(base64);
    line("wxBase64Decode()",
         wxString::FromUTF8(static_cast<const char*>(decoded.GetData()), decoded.GetDataLen()) ==
                 trimmed
             ? wxString("round trip OK")
             : wxString("mismatch"));
    const wxURI uri("https://example.org/search?q=" + trimmed);
    line("wxURI::BuildURI()", uri.BuildURI());

    // Comparing as the user's language expects (accents, case).
    line("CmpNoCase(Upper())", wxString::Format("%d", trimmed.CmpNoCase(trimmed.Upper())));
    // Narrow string literals must stay ASCII (they are converted using the C
    // locale), so the accented word is a wide literal passed as an argument.
    const wxString apple(L"\u00e4pfel");
    line("wxUILocale compare",
         wxString::Format("\"Zebra\" vs \"%s\": %d (plain operator<: %d)", apple,
                          wxUILocale::GetCurrent().CompareStrings("Zebra", apple),
                          wxString("Zebra") < apple ? -1 : 1));

    m_analysis->ChangeValue(out);
}

void StringsPage::RunRegex()
{
    const wxString subject = m_subject->GetValue();
    wxString out;

    int flags = wxRE_DEFAULT;
    if (m_ignoreCase->GetValue())
        flags |= wxRE_ICASE;

    wxRegEx regex;
    wxString error;
    {
        // Compile() reports syntax errors through wxLog: capture the text.
        wxLogBuffer capture;
        wxLog* const previous = wxLog::SetActiveTarget(&capture);
        regex.Compile(m_pattern->GetValue(), flags);
        wxLog::SetActiveTarget(previous);
        error = capture.GetBuffer();
    }
    if (!regex.IsValid()) {
        m_matches->ChangeValue("Invalid pattern:\n" + error);
        return;
    }

    // Find all the matches by searching again after each one.
    size_t offset = 0, found = 0;
    while (offset <= subject.length() && regex.Matches(subject.Mid(offset))) {
        size_t start = 0, length = 0;
        regex.GetMatch(&start, &length, 0);
        out += wxString::Format("Match %zu at %zu: \"%s\"\n", ++found, offset + start,
                                regex.GetMatch(subject.Mid(offset), 0));
        // Group 0 is the whole match, the others the parenthesised parts.
        for (size_t group = 1; group < regex.GetMatchCount(); ++group) {
            out += wxString::Format("    group %zu: \"%s\"\n", group,
                                    regex.GetMatch(subject.Mid(offset), group));
        }
        offset += start + wxMax(length, static_cast<size_t>(1));
    }
    if (!found)
        out += "No match.\n";

    wxString replaced = subject;
    const int replacements = regex.ReplaceAll(&replaced, m_replacement->GetValue());
    out += wxString::Format("\nReplaceAll(): %d replacement(s)\n%s\n", replacements, replaced);
    m_matches->ChangeValue(out);
}

WXSHOWCASE_PAGE(StringsPage, core::category::kBase, 10, "Strings, Unicode and regular expressions",
                "wxString at work on any text you type: searching, splitting, number "
                "conversion and formatting, code points, encodings, Base64 and URIs, with a "
                "live regular expression tester.",
                "wxString", "wxUniChar", "wxStringTokenizer", "wxMBConv", "wxCSConv",
                "wxNumberFormatter", "wxRegEx", "wxURI", "wxUILocale", "wxMemoryBuffer");

}  // namespace
