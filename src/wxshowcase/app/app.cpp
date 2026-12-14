#include "wxshowcase/app/app.hpp"

#include "wxshowcase/app/main_frame.hpp"
#include "wxshowcase/core/page_registry.hpp"
#include "wxshowcase/ui/demo_page.hpp"

#include <wx/cmdline.h>
#include <wx/config.h>
#include <wx/crt.h>
#include <wx/debug.h>
#include <wx/filesys.h>
#include <wx/fs_arc.h>
#include <wx/fs_mem.h>
#include <wx/image.h>
#include <wx/log.h>
#include <wx/msgout.h>
#include <wx/translation.h>
#include <wx/uilocale.h>

namespace wxshowcase::app {

void App::OnInitCmdLine(wxCmdLineParser& parser)
{
    wxApp::OnInitCmdLine(parser);  // adds --help and --verbose

    static const wxCmdLineEntryDesc entries[] = {
        {wxCMD_LINE_SWITCH, "l", "list-pages", "print the names of all demo pages and exit",
         wxCMD_LINE_VAL_NONE, 0},
        {wxCMD_LINE_OPTION, "p", "page", "open this page (title or unique prefix) at start-up",
         wxCMD_LINE_VAL_STRING, 0},
        {wxCMD_LINE_OPTION, "a", "appearance", "use the 'system', 'light' or 'dark' appearance",
         wxCMD_LINE_VAL_STRING, 0},
        {wxCMD_LINE_OPTION, "L", "lang", "user interface language, e.g. 'fr' or 'de'",
         wxCMD_LINE_VAL_STRING, 0},
        {wxCMD_LINE_OPTION, "", "tour",
         "visit every page, saving screenshots to this directory where possible, and exit",
         wxCMD_LINE_VAL_STRING, 0},
        wxCMD_LINE_DESC_END,
    };
    parser.SetDesc(entries);
    parser.SetLogo("wxWidgets Showcase - a tour of the wxWidgets library");
}

bool App::OnCmdLineParsed(wxCmdLineParser& parser)
{
    if (!wxApp::OnCmdLineParsed(parser))
        return false;

    m_listPages = parser.Found("list-pages");
    parser.Found("page", &m_startPage);
    parser.Found("tour", &m_tourDir);
    parser.Found("lang", &m_language);

    if (parser.Found("appearance", &m_appearance)) {
        m_appearance.MakeLower();
        if (m_appearance != "system" && m_appearance != "light" && m_appearance != "dark") {
            wxMessageOutput::Get()->Printf("Unknown appearance '%s'.\n", m_appearance);
            parser.Usage();
            return false;
        }
    }
    return true;
}

bool App::OnInit()
{
    // These determine, among other things, where wxConfig and wxStandardPaths
    // put the files of this program.
    SetAppName("wxshowcase");
    SetAppDisplayName("wxWidgets Showcase");
    SetVendorName("wxshowcase");

    if (!wxApp::OnInit())  // parses the command line
        return false;

    if (m_listPages) {
        ListPages();
        return true;  // OnRun() returns immediately in this case
    }

    // Use the user's regional settings for dates, numbers and so on.
    wxUILocale::UseDefault();
    InitTranslations();
    ApplyAppearance();

    wxInitAllImageHandlers();
    wxFileSystem::AddHandler(new wxMemoryFSHandler);
    wxFileSystem::AddHandler(new wxArchiveFSHandler);

    auto* frame = new MainFrame;
    frame->Show();

    if (!m_tourDir.empty()) {
        // Nobody is there to answer an assertion dialog during an unattended
        // run: report failed assertions on the standard error stream instead.
        wxSetAssertHandler([](const wxString& file, int line, const wxString& function,
                              const wxString& condition, const wxString& message) {
            wxFprintf(stderr, "ASSERT %s:%d in %s(): \"%s\" %s\n", file, line, function,
                      condition, message);
        });
        frame->StartTour(m_tourDir);
    } else {
        wxString page = m_startPage;
        if (page.empty())
            page = wxConfigBase::Get()->Read("/LastPage", wxString());
        if (page.empty() || !frame->ShowPage(page)) {
            if (!m_startPage.empty())
                wxLogWarning("There is no page called \"%s\".", m_startPage);
            frame->ShowFirstPage();
        }
    }
    return true;
}

int App::OnRun()
{
    if (m_listPages)
        return 0;
    return wxApp::OnRun();
}

void App::ApplyAppearance()
{
    if (m_appearance.empty())
        m_appearance = wxConfigBase::Get()->Read("/Appearance", "system");

    Appearance appearance = Appearance::System;
    if (m_appearance == "light")
        appearance = Appearance::Light;
    else if (m_appearance == "dark")
        appearance = Appearance::Dark;
    else
        m_appearance = "system";

    // New in wxWidgets 3.3: must be called before any window is created.
    if (appearance != Appearance::System && SetAppearance(appearance) != AppearanceResult::Ok)
        wxLogDebug("The %s appearance is not supported on this platform.", m_appearance);
}

void App::InitTranslations()
{
    wxFileTranslationsLoader::AddCatalogLookupPathPrefix(ui::DataPath("locale"));

    auto* translations = new wxTranslations;
    wxTranslations::Set(translations);
    if (!m_language.empty())
        translations->SetLanguage(m_language);
    translations->AddStdCatalog();          // wxWidgets' own messages
    translations->AddCatalog("wxshowcase"); // ours, used by the i18n page
}

void App::ListPages() const
{
    wxMessageOutput* out = wxMessageOutput::Get();
    for (const core::PageInfo* page : core::PageRegistry::Global().All())
        out->Printf("%s / %s", page->category, page->title);
}

}  // namespace wxshowcase::app
