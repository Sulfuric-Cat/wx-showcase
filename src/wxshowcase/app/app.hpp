#pragma once

#include <wx/app.h>
#include <wx/string.h>

namespace wxshowcase::app {

class App : public wxApp {
public:
    bool OnInit() override;
    int OnRun() override;

    void OnInitCmdLine(wxCmdLineParser& parser) override;
    bool OnCmdLineParsed(wxCmdLineParser& parser) override;

    // "system", "light" or "dark": what was asked for on the command line or,
    // failing that, saved by the View > Appearance menu.
    wxString GetAppearanceName() const { return m_appearance; }

private:
    void ApplyAppearance();
    void InitTranslations();
    void ListPages() const;

    wxString m_startPage;
    wxString m_tourDir;
    wxString m_appearance;
    wxString m_language;
    bool m_listPages = false;
};

}  // namespace wxshowcase::app

wxDECLARE_APP(wxshowcase::app::App);
