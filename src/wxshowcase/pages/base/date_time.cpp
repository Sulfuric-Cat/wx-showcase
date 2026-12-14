#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/datectrl.h>
#include <wx/dateevt.h>
#include <wx/datetime.h>
#include <wx/timer.h>

namespace {

using namespace wxshowcase;

class DateTimePage : public wxPanel {
public:
    explicit DateTimePage(wxWindow* parent);

private:
    void ShowNow();
    void ShowDate(const wxDateTime& date);
    void Parse();

    wxTimer m_timer;
    wxStaticText* m_clock = nullptr;
    wxTextCtrl* m_now = nullptr;
    wxTextCtrl* m_dateInfo = nullptr;
    wxTextCtrl* m_parseInput = nullptr;
    wxStaticText* m_parseResult = nullptr;
};

DateTimePage::DateTimePage(wxWindow* parent) : wxPanel(parent), m_timer(this)
{
    // --- Now ---------------------------------------------------------------
    auto* now = new wxStaticBoxSizer(wxVERTICAL, this, "wxDateTime::Now() in various forms");
    m_clock = new wxStaticText(now->GetStaticBox(), wxID_ANY, wxString());
    m_clock->SetFont(GetFont().Scaled(2.0f).Bold());
    m_now = ui::NewOutput(now->GetStaticBox(), 11);
    now->Add(m_clock, wxSizerFlags().Border());
    now->Add(m_now, ui::Fill(1));

    // --- A date ------------------------------------------------------------
    auto* date = new wxStaticBoxSizer(wxVERTICAL, this, "Facts about a date");
    auto* picker = new wxDatePickerCtrl(date->GetStaticBox(), wxID_ANY, wxDateTime::Today(),
                                        wxDefaultPosition, wxDefaultSize,
                                        wxDP_DROPDOWN | wxDP_SHOWCENTURY);
    m_dateInfo = ui::NewOutput(date->GetStaticBox(), 11);
    date->Add(picker, wxSizerFlags().Border());
    date->Add(m_dateInfo, ui::Fill(1));
    picker->Bind(wxEVT_DATE_CHANGED, [this](wxDateEvent& event) { ShowDate(event.GetDate()); });

    // --- Parsing -----------------------------------------------------------
    auto* parse = new wxStaticBoxSizer(wxVERTICAL, this, "Parsing dates typed by the user");
    m_parseInput = new wxTextCtrl(parse->GetStaticBox(), wxID_ANY, "25 December 2026 18:30");
    m_parseResult = ui::Label(parse->GetStaticBox(), wxString());
    parse->Add(m_parseInput, ui::Fill());
    parse->Add(m_parseResult, ui::Fill());
    parse->Add(ui::Note(parse->GetStaticBox(),
                        "Try \"2027-02-28T07:45:00\", \"next friday\", \"tomorrow\", "
                        "\"3/4/2027\" or \"Sat, 12 Dec 2026 10:00:00 +0100\"."),
               wxSizerFlags().Border(wxLEFT | wxRIGHT | wxBOTTOM));
    m_parseInput->Bind(wxEVT_TEXT, [this](wxCommandEvent&) { Parse(); });

    auto* top = new wxBoxSizer(wxHORIZONTAL);
    top->Add(now, ui::Fill(1));
    top->Add(date, ui::Fill(1));
    auto* sizer = new wxBoxSizer(wxVERTICAL);
    sizer->Add(top, wxSizerFlags(1).Expand());
    sizer->Add(parse, ui::Fill());
    SetSizer(sizer);

    Bind(wxEVT_TIMER, [this](wxTimerEvent&) {
        if (IsShownOnScreen())
            ShowNow();
    });
    m_timer.Start(1000);
    ShowNow();
    ShowDate(wxDateTime::Today());
    Parse();
}

void DateTimePage::ShowNow()
{
    const wxDateTime now = wxDateTime::Now();
    m_clock->SetLabel(now.FormatTime());

    wxString out;
    const auto line = [&out](const char* label, const wxString& value) {
        out += wxString::Format("%-26s %s\n", label, value);
    };
    // Format() without arguments and FormatDate()/FormatTime() follow the
    // conventions of the user's locale; the ISO forms never change.
    line("Format()", now.Format());
    line("FormatDate()", now.FormatDate());
    line("FormatISOCombined()", now.FormatISOCombined());
    line("Format(\"%A, %d %B %Y\")", now.Format("%A, %d %B %Y"));
    line("Format(\"%H:%M:%S %Z\")", now.Format("%H:%M:%S %Z"));
    line("UTC", now.ToUTC().FormatISOCombined(' '));
    // The same instant shown for other time zones.
    line("New York (EST)", now.Format("%H:%M", wxDateTime::EST));
    line("Tokyo (UTC+9)", now.Format("%H:%M", wxDateTime::GMT9));
    line("Daylight saving time now", now.IsDST() == 1 ? "yes" : "no");
    line("Seconds since 1970", wxString::Format("%lld", static_cast<long long>(now.GetTicks())));
    line("wxGetUTCTimeMillis()", wxGetUTCTimeMillis().ToString() + " ms");
    m_now->ChangeValue(out);
}

void DateTimePage::ShowDate(const wxDateTime& date)
{
    if (!date.IsValid())
        return;
    wxString out;
    const auto line = [&out](const char* label, const wxString& value) {
        out += wxString::Format("%-24s %s\n", label, value);
    };
    const int year = date.GetYear();
    line("Day of the week", wxDateTime::GetWeekDayName(date.GetWeekDay()));
    line("Day of the year", wxString::Format("%d of %d", static_cast<int>(date.GetDayOfYear()),
                                             static_cast<int>(wxDateTime::GetNumberOfDays(year))));
    line("ISO week number", wxString::Format("%d", static_cast<int>(date.GetWeekOfYear())));
    line("Days in this month",
         wxString::Format("%d", static_cast<int>(
                                    wxDateTime::GetNumberOfDays(date.GetMonth(), year))));
    line("Leap year", wxDateTime::IsLeapYear(year) ? "yes" : "no");
    line("Working day", date.IsWorkDay() ? "yes" : "no");
    line("Julian day number", wxString::Format("%.1f", date.GetJulianDayNumber()));

    // Arithmetic: wxDateSpan counts in calendar units, wxTimeSpan in time.
    line("One month later", (date + wxDateSpan::Month()).FormatISODate());
    line("90 days later", (date + wxDateSpan::Days(90)).FormatISODate());
    line("Last day of the month", date.GetLastMonthDay().FormatISODate());
    wxDateTime friday = date;
    friday.SetToNextWeekDay(wxDateTime::Fri);
    line("Next Friday", friday.FormatISODate());

    const wxTimeSpan difference = date - wxDateTime::Today();
    line("From today", difference.IsNull()
                           ? wxString("this is today")
                           : wxString::Format("%d days %s", abs(difference.GetDays()),
                                              difference.IsNegative() ? "ago" : "ahead"));
    const wxDateTime newYear(1, wxDateTime::Jan, wxDateTime::Now().GetYear() + 1);
    line("Until the new year", (newYear - wxDateTime::Now()).Format("%D days %H h %M min"));
    m_dateInfo->ChangeValue(out);
}

void DateTimePage::Parse()
{
    const wxString text = m_parseInput->GetValue();
    wxDateTime result;
    wxString::const_iterator end;
    const char* method = nullptr;

    // Strict formats first, then the free-form parser.
    if (result.ParseISOCombined(text))
        method = "ParseISOCombined()";
    else if (result.ParseRfc822Date(text, &end))
        method = "ParseRfc822Date()";
    else if (result.ParseDateTime(text, &end) && end == text.end())
        method = "ParseDateTime()";
    else if (result.ParseDate(text, &end) && end == text.end())
        method = "ParseDate()";

    if (method) {
        m_parseResult->SetLabel(wxString::Format("%s understood it as %s (%s)", method,
                                                 result.FormatISOCombined(' '),
                                                 result.Format("%A")));
    } else {
        m_parseResult->SetLabel("Not recognised as a date. (Invalid input is rejected rather "
                                "than guessed at.)");
    }
}

WXSHOWCASE_PAGE(DateTimePage, core::category::kBase, 20, "Dates and times",
                "The current time in local and other time zones and formats, facts and "
                "arithmetic about any date, and parsing of dates in strict and free formats.",
                "wxDateTime", "wxDateSpan", "wxTimeSpan", "wxDatePickerCtrl", "wxTimer");

}  // namespace
