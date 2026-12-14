#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/choice.h>
#include <wx/intl.h>
#include <wx/log.h>
#include <wx/numformatter.h>
#include <wx/spinctrl.h>
#include <wx/translation.h>
#include <wx/uilocale.h>

namespace {

using namespace wxshowcase;

class I18nPage : public wxPanel {
public:
    explicit I18nPage(wxWindow* parent);

private:
    void DescribeLocale(const wxString& tag);
    void SetLanguage(const wxString& tag);
    void BuildSample();

    wxTextCtrl* m_localeInfo = nullptr;
    wxPanel* m_sample = nullptr;
    wxString m_language = "en";
    int m_fileCount = 3;
};

I18nPage::I18nPage(wxWindow* parent) : wxPanel(parent)
{
    // --- wxUILocale ----------------------------------------------------------
    auto* locales = new wxStaticBoxSizer(wxVERTICAL, this,
                                         "wxUILocale: the conventions of a language and region");
    auto* localeChoice = new wxChoice(locales->GetStaticBox(), wxID_ANY);
    localeChoice->Append("The user's default locale", new wxStringClientData(wxString()));
    for (const char* tag : {"en-US", "en-GB", "fr-FR", "de-DE", "es-MX", "it-IT", "ru-RU",
                            "ja-JP", "zh-CN", "ar-EG", "hi-IN", "pt-BR"})
        localeChoice->Append(tag, new wxStringClientData(tag));
    localeChoice->SetSelection(0);
    m_localeInfo = ui::NewOutput(locales->GetStaticBox(), 16);
    locales->Add(localeChoice, wxSizerFlags().Border());
    locales->Add(m_localeInfo, ui::Fill(1));
    localeChoice->Bind(wxEVT_CHOICE, [this, localeChoice](wxCommandEvent& event) {
        DescribeLocale(static_cast<wxStringClientData*>(
                           localeChoice->GetClientObject(static_cast<unsigned>(event.GetSelection())))
                           ->GetData());
    });

    // --- wxTranslations ------------------------------------------------------
    auto* translations = new wxStaticBoxSizer(wxVERTICAL, this,
                                              "wxTranslations: message catalogs");
    wxWindow* box = translations->GetStaticBox();
    auto* languageChoice = new wxChoice(box, wxID_ANY);
    languageChoice->Append("English (the language of the source code)",
                           new wxStringClientData("en"));
    // The catalogs found in data/locale/<language>/wxshowcase.mo.
    wxArrayString available = wxTranslations::Get()
                                  ? wxTranslations::Get()->GetAvailableTranslations("wxshowcase")
                                  : wxArrayString();
    available.Sort();
    for (const wxString& tag : available) {
        // wxWidgets knows the names of the languages, in English and natively.
        const wxLanguageInfo* info = wxUILocale::FindLanguageInfo(tag);
        languageChoice->Append(info ? wxString::Format("%s - %s", info->Description,
                                                       info->DescriptionNative)
                                    : tag,
                               new wxStringClientData(tag));
    }
    languageChoice->SetSelection(0);
    // Start with the language the program is already using: the one given
    // with --lang or, failing that, the user's own if there is a catalog.
    if (wxTranslations* current = wxTranslations::Get()) {
        const wxString best = current->GetBestTranslation("wxshowcase", wxLANGUAGE_ENGLISH_US);
        for (unsigned i = 1; i < languageChoice->GetCount(); ++i) {
            const wxString tag =
                static_cast<wxStringClientData*>(languageChoice->GetClientObject(i))->GetData();
            if (best == tag || best.BeforeFirst('_') == tag) {
                languageChoice->SetSelection(static_cast<int>(i));
                m_language = tag;
            }
        }
    }
    m_sample = new wxPanel(box, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_THEME);
    translations->Add(languageChoice, wxSizerFlags().Border());
    translations->Add(m_sample, ui::Fill(1));
    translations->Add(
        ui::Note(box, available.empty()
                          ? "No catalogs were found: they are compiled from data/locale/*.po "
                            "when gettext (msgfmt) is available at build time."
                          : "The texts above are looked up in catalogs compiled from "
                            "data/locale/*/wxshowcase.po."),
        wxSizerFlags().Border(wxLEFT | wxRIGHT | wxBOTTOM));
    languageChoice->Bind(wxEVT_CHOICE, [this, languageChoice](wxCommandEvent& event) {
        SetLanguage(static_cast<wxStringClientData*>(languageChoice->GetClientObject(
                                                         static_cast<unsigned>(event.GetSelection())))
                        ->GetData());
    });

    auto* sizer = new wxBoxSizer(wxHORIZONTAL);
    sizer->Add(locales, ui::Fill(1));
    sizer->Add(translations, ui::Fill(1));
    SetSizer(sizer);

    DescribeLocale(wxString());
    BuildSample();
}

void I18nPage::DescribeLocale(const wxString& tag)
{
    // A wxUILocale object can be queried without changing the locale the
    // program itself uses.
    const wxUILocale locale = tag.empty() ? wxUILocale::GetCurrent() : wxUILocale::FromTag(tag);
    wxString out;
    const auto line = [&out](const char* label, const wxString& value) {
        out += wxString::Format("%-20s %s\n", label, value);
    };

    line("Name", locale.GetName());
    if (!tag.empty() && !locale.IsSupported()) {
        out += "\nThis locale is not available on this system.\n"
               "(On Linux, locales have to be generated, e.g. with locale-gen.)\n";
        m_localeInfo->ChangeValue(out);
        return;
    }
    line("Language", wxString::Format("%s (%s)",
                                      locale.GetLocalizedName(wxLOCALE_NAME_LANGUAGE,
                                                              wxLOCALE_FORM_ENGLISH),
                                      locale.GetLocalizedName(wxLOCALE_NAME_LANGUAGE,
                                                              wxLOCALE_FORM_NATIVE)));
    line("Country", wxString::Format("%s (%s)",
                                     locale.GetLocalizedName(wxLOCALE_NAME_COUNTRY,
                                                             wxLOCALE_FORM_ENGLISH),
                                     locale.GetLocalizedName(wxLOCALE_NAME_COUNTRY,
                                                             wxLOCALE_FORM_NATIVE)));
    line("Writing direction",
         locale.GetLayoutDirection() == wxLayout_RightToLeft ? "right to left" : "left to right");
    line("Short date format", locale.GetInfo(wxLOCALE_SHORT_DATE_FMT));
    line("Long date format", locale.GetInfo(wxLOCALE_LONG_DATE_FMT));
    line("Time format", locale.GetInfo(wxLOCALE_TIME_FMT));
    line("Decimal point", "\"" + locale.GetInfo(wxLOCALE_DECIMAL_POINT) + "\"");
    line("Thousands separator", "\"" + locale.GetInfo(wxLOCALE_THOUSANDS_SEP) + "\"");

    wxString months, days;
    for (int month = 0; month < 12; ++month) {
        months += locale.GetMonthName(static_cast<wxDateTime::Month>(month),
                                      wxDateTime::Name_Abbr) + " ";
    }
    for (int day = 0; day < 7; ++day)
        days += locale.GetWeekDayName(static_cast<wxDateTime::WeekDay>(day)) + " ";
    line("Months", months);
    line("Week days", days);

    if (tag.empty()) {
        // Formatting functions use the current locale of the program.
        out += "\nWith the current locale:\n";
        line("  a number", wxNumberFormatter::ToString(1234567.891, 2));
        line("  today", wxDateTime::Today().FormatDate());
        wxString preferred;
        for (const wxString& language : wxUILocale::GetPreferredUILanguages())
            preferred += language + " ";
        line("  UI languages", preferred);
    }
    m_localeInfo->ChangeValue(out);
}

void I18nPage::SetLanguage(const wxString& tag)
{
    m_language = tag;
    // A translations object for the chosen language replaces the global one
    // (which wxTranslations::Set() deletes).
    auto* translations = new wxTranslations;
    translations->SetLanguage(tag);
    translations->AddStdCatalog();
    if (!translations->AddCatalog("wxshowcase") && tag != "en")
        wxLogWarning("No catalog for \"%s\"", tag);
    wxTranslations::Set(translations);
    wxLogMessage("Language set to \"%s\"", tag);
    BuildSample();
}

void I18nPage::BuildSample()
{
    // Texts are translated when they are used, so the simplest way to switch
    // language at run time is to create the windows again.
    m_sample->DestroyChildren();
    const wxLanguageInfo* info = wxUILocale::FindLanguageInfo(m_language);
    // Arabic, Hebrew... are laid out from right to left: sizers mirror
    // everything automatically.
    m_sample->SetLayoutDirection(info && info->LayoutDirection == wxLayout_RightToLeft
                                     ? wxLayout_RightToLeft
                                     : wxLayout_LeftToRight);

    auto* sizer = new wxBoxSizer(wxVERTICAL);
    // _() marks a string for extraction and translates it at run time.
    auto* welcome = new wxStaticText(m_sample, wxID_ANY, _("Welcome to the showcase!"));
    welcome->SetFont(GetFont().Scaled(1.4f).Bold());
    sizer->Add(welcome, wxSizerFlags().Border());

    // Day and month names in the chosen language, where its locale exists.
    const wxDateTime today = wxDateTime::Today();
    const wxUILocale locale = wxUILocale::FromTag(m_language);
    const wxString date = locale.IsSupported()
                              ? wxString::Format("%s %d %s %d",
                                                 locale.GetWeekDayName(today.GetWeekDay()),
                                                 static_cast<int>(today.GetDay()),
                                                 locale.GetMonthName(today.GetMonth()),
                                                 today.GetYear())
                              : today.FormatISODate();
    sizer->Add(new wxStaticText(m_sample, wxID_ANY, wxString::Format(_("Today is %s."), date)),
               wxSizerFlags().Border(wxLEFT | wxRIGHT | wxBOTTOM));
    sizer->Add(new wxStaticText(m_sample, wxID_ANY, _("Save changes before closing?")),
               wxSizerFlags().Border(wxLEFT | wxRIGHT | wxBOTTOM));

    auto* buttons = new wxBoxSizer(wxHORIZONTAL);
    buttons->Add(new wxButton(m_sample, wxID_ANY, _("Open file")), wxSizerFlags().Border(wxRIGHT));
    buttons->Add(new wxButton(m_sample, wxID_ANY, _("Cancel")));
    sizer->Add(buttons, wxSizerFlags().Border(wxLEFT | wxRIGHT | wxBOTTOM));

    // Plural forms: languages have between one and six of them, chosen by
    // a formula stored in the catalog.
    auto* pluralRow = new wxBoxSizer(wxHORIZONTAL);
    auto* count = new wxSpinCtrl(m_sample, wxID_ANY, wxString(), wxDefaultPosition, wxDefaultSize,
                                 wxSP_ARROW_KEYS, 0, 200, m_fileCount);
    auto* plural = new wxStaticText(m_sample, wxID_ANY, wxString());
    const auto update = [this, plural] {
        plural->SetLabel(wxString::Format(
            wxPLURAL("%d file selected", "%d files selected", m_fileCount), m_fileCount));
        m_sample->Layout();
    };
    count->Bind(wxEVT_SPINCTRL, [this, update](wxSpinEvent& event) {
        m_fileCount = event.GetPosition();
        update();
    });
    pluralRow->Add(count, wxSizerFlags().CentreVertical().Border(wxRIGHT));
    pluralRow->Add(plural, wxSizerFlags().CentreVertical());
    sizer->Add(pluralRow, wxSizerFlags().Border(wxLEFT | wxRIGHT | wxBOTTOM));
    update();

    // The same English word, told apart by a context.
    sizer->Add(new wxStaticText(m_sample, wxID_ANY,
                                wxString::Format("\"Open\": %s (command) / %s (state)",
                                                 wxGETTEXT_IN_CONTEXT("command", "Open"),
                                                 wxGETTEXT_IN_CONTEXT("state", "Open"))),
               wxSizerFlags().Border(wxLEFT | wxRIGHT | wxBOTTOM));

    m_sample->SetSizer(sizer);
    m_sample->Layout();
    Layout();
}

WXSHOWCASE_PAGE(I18nPage, core::category::kBase, 90, "Internationalisation",
                "Regional conventions for dates, numbers and names in any locale, and message "
                "catalogs switched at run time, with plural forms, message contexts and "
                "right-to-left layout.",
                "wxUILocale", "wxLocaleIdent", "wxTranslations", "wxFileTranslationsLoader",
                "wxLanguageInfo", "wxNumberFormatter");

}  // namespace
