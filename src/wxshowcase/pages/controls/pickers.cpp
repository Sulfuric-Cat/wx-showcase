#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/calctrl.h>
#include <wx/clrpicker.h>
#include <wx/datectrl.h>
#include <wx/dateevt.h>
#include <wx/filepicker.h>
#include <wx/fontpicker.h>
#include <wx/log.h>
#include <wx/stdpaths.h>
#include <wx/timectrl.h>

namespace {

using namespace wxshowcase;

class PickersPage : public ui::DemoPage {
public:
    explicit PickersPage(wxWindow* parent);
};

PickersPage::PickersPage(wxWindow* parent) : DemoPage(parent)
{
    // --- Colour and font ---------------------------------------------------
    auto* looks = AddSection("wxColourPickerCtrl and wxFontPickerCtrl");
    auto* looksGrid = new wxFlexGridSizer(2, FromDIP(wxSize(8, 6)));
    looksGrid->AddGrowableCol(1, 1);
    looks->Add(looksGrid, ui::Fill());

    auto* sample = new wxStaticText(Box(looks), wxID_ANY,
                                    "The quick brown fox jumps over the lazy dog");
    auto* colour = new wxColourPickerCtrl(Box(looks), wxID_ANY, wxColour(41, 128, 185),
                                          wxDefaultPosition, wxDefaultSize,
                                          wxCLRP_USE_TEXTCTRL | wxCLRP_SHOW_ALPHA);
    auto* font = new wxFontPickerCtrl(Box(looks), wxID_ANY, GetFont(), wxDefaultPosition,
                                      wxDefaultSize,
                                      wxFNTP_FONTDESC_AS_LABEL | wxFNTP_USEFONT_FOR_LABEL);
    sample->SetForegroundColour(colour->GetColour());
    looksGrid->Add(ui::Label(Box(looks), "Colour (with alpha):"), wxSizerFlags().CentreVertical());
    looksGrid->Add(colour, wxSizerFlags().Expand());
    looksGrid->Add(ui::Label(Box(looks), "Font:"), wxSizerFlags().CentreVertical());
    looksGrid->Add(font, wxSizerFlags().Expand());
    looksGrid->Add(ui::Label(Box(looks), "Result:"), wxSizerFlags().CentreVertical());
    looksGrid->Add(sample, wxSizerFlags().Expand());

    colour->Bind(wxEVT_COLOURPICKER_CHANGED, [sample](wxColourPickerEvent& event) {
        sample->SetForegroundColour(event.GetColour());
        sample->Refresh();
        wxLogMessage("wxEVT_COLOURPICKER_CHANGED: %s",
                     event.GetColour().GetAsString(wxC2S_CSS_SYNTAX));
    });
    font->Bind(wxEVT_FONTPICKER_CHANGED, [this, sample](wxFontPickerEvent& event) {
        sample->SetFont(event.GetFont());
        Layout();
        wxLogMessage("wxEVT_FONTPICKER_CHANGED: %s", event.GetFont().GetNativeFontInfoUserDesc());
    });

    // --- Files and directories --------------------------------------------
    auto* files = AddSection("wxFilePickerCtrl and wxDirPickerCtrl");
    auto* filesGrid = new wxFlexGridSizer(2, FromDIP(wxSize(8, 6)));
    filesGrid->AddGrowableCol(1, 1);
    files->Add(filesGrid, ui::Fill());

    const wxString documents = wxStandardPaths::Get().GetDocumentsDir();
    filesGrid->Add(ui::Label(Box(files), "Open a file:"), wxSizerFlags().CentreVertical());
    filesGrid->Add(new wxFilePickerCtrl(Box(files), wxID_ANY, wxString(), "Choose a file",
                                        "Images (*.png;*.jpg)|*.png;*.jpg|All files (*.*)|*.*",
                                        wxDefaultPosition, wxDefaultSize,
                                        wxFLP_OPEN | wxFLP_FILE_MUST_EXIST | wxFLP_USE_TEXTCTRL),
                   wxSizerFlags().Expand());
    filesGrid->Add(ui::Label(Box(files), "Save a file:"), wxSizerFlags().CentreVertical());
    filesGrid->Add(new wxFilePickerCtrl(Box(files), wxID_ANY, wxString(), "Save as",
                                        "Text files (*.txt)|*.txt", wxDefaultPosition,
                                        wxDefaultSize,
                                        wxFLP_SAVE | wxFLP_OVERWRITE_PROMPT | wxFLP_USE_TEXTCTRL),
                   wxSizerFlags().Expand());
    filesGrid->Add(ui::Label(Box(files), "Directory:"), wxSizerFlags().CentreVertical());
    filesGrid->Add(new wxDirPickerCtrl(Box(files), wxID_ANY, documents, "Choose a directory",
                                       wxDefaultPosition, wxDefaultSize,
                                       wxDIRP_USE_TEXTCTRL | wxDIRP_DIR_MUST_EXIST),
                   wxSizerFlags().Expand());

    Bind(wxEVT_FILEPICKER_CHANGED, [](wxFileDirPickerEvent& event) {
        wxLogMessage("wxEVT_FILEPICKER_CHANGED: %s", event.GetPath());
    });
    Bind(wxEVT_DIRPICKER_CHANGED, [](wxFileDirPickerEvent& event) {
        wxLogMessage("wxEVT_DIRPICKER_CHANGED: %s", event.GetPath());
    });

    // --- Date and time -----------------------------------------------------
    auto* dates = AddSection("wxDatePickerCtrl, wxTimePickerCtrl and wxCalendarCtrl", wxHORIZONTAL);
    auto* dateGrid = new wxFlexGridSizer(2, FromDIP(wxSize(8, 6)));
    dateGrid->Add(ui::Label(Box(dates), "Date:"), wxSizerFlags().CentreVertical());
    auto* date = new wxDatePickerCtrl(Box(dates), wxID_ANY, wxDateTime::Today(), wxDefaultPosition,
                                      wxDefaultSize, wxDP_DROPDOWN | wxDP_SHOWCENTURY);
    dateGrid->Add(date);
    dateGrid->Add(ui::Label(Box(dates), "Optional date:"), wxSizerFlags().CentreVertical());
    dateGrid->Add(new wxDatePickerCtrl(Box(dates), wxID_ANY, wxDefaultDateTime, wxDefaultPosition,
                                       wxDefaultSize, wxDP_DEFAULT | wxDP_ALLOWNONE));
    dateGrid->Add(ui::Label(Box(dates), "Limited to this year:"), wxSizerFlags().CentreVertical());
    auto* limited = new wxDatePickerCtrl(Box(dates), wxID_ANY, wxDateTime::Today());
    const int year = wxDateTime::Today().GetYear();
    limited->SetRange(wxDateTime(1, wxDateTime::Jan, year), wxDateTime(31, wxDateTime::Dec, year));
    dateGrid->Add(limited);
    dateGrid->Add(ui::Label(Box(dates), "Time:"), wxSizerFlags().CentreVertical());
    dateGrid->Add(new wxTimePickerCtrl(Box(dates), wxID_ANY, wxDateTime::Now()));
    dates->Add(dateGrid, ui::Cell().Top());

    auto* calendar = new wxCalendarCtrl(Box(dates), wxID_ANY, wxDateTime::Today(),
                                        wxDefaultPosition, wxDefaultSize,
                                        wxCAL_MONDAY_FIRST | wxCAL_SHOW_HOLIDAYS |
                                            wxCAL_SHOW_WEEK_NUMBERS |
                                            wxCAL_SHOW_SURROUNDING_WEEKS);
    // Individual days can be marked or given their own attributes (the
    // native GTK control only supports marking).
    calendar->Mark(1, true);
    calendar->Mark(15, true);
    auto* attr = new wxCalendarDateAttr(wxCAL_BORDER_ROUND, *wxRED);
    calendar->SetAttr(20, attr);
    dates->Add(calendar, ui::Cell());

    Bind(wxEVT_DATE_CHANGED, [](wxDateEvent& event) {
        wxLogMessage("wxEVT_DATE_CHANGED: %s", event.GetDate().IsValid()
                                                   ? event.GetDate().FormatISODate()
                                                   : wxString("no date"));
    });
    Bind(wxEVT_TIME_CHANGED, [](wxDateEvent& event) {
        wxLogMessage("wxEVT_TIME_CHANGED: %s", event.GetDate().FormatISOTime());
    });
    calendar->Bind(wxEVT_CALENDAR_SEL_CHANGED, [date](wxCalendarEvent& event) {
        date->SetValue(event.GetDate());
        wxLogMessage("wxEVT_CALENDAR_SEL_CHANGED: %s, week %d", event.GetDate().FormatISODate(),
                     static_cast<int>(event.GetDate().GetWeekOfYear()));
    });
    calendar->Bind(wxEVT_CALENDAR_DOUBLECLICKED, [](wxCalendarEvent& event) {
        wxLogMessage("wxEVT_CALENDAR_DOUBLECLICKED: %s", event.GetDate().FormatISODate());
    });
}

WXSHOWCASE_PAGE(PickersPage, core::category::kControls, 50, "Pickers",
                "Compact controls that open the platform's colour, font, file, directory, date "
                "and time choosers, plus the month calendar.",
                "wxColourPickerCtrl", "wxFontPickerCtrl", "wxFilePickerCtrl", "wxDirPickerCtrl",
                "wxDatePickerCtrl", "wxTimePickerCtrl", "wxCalendarCtrl", "wxCalendarDateAttr");

}  // namespace
