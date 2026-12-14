#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/bmpbndl.h>
#include <wx/filename.h>
#include <wx/filesys.h>
#include <wx/fs_mem.h>
#include <wx/gauge.h>
#include <wx/html/helpctrl.h>
#include <wx/html/htmlwin.h>
#include <wx/html/m_templ.h>
#include <wx/log.h>
#include <wx/sstream.h>
#include <wx/utils.h>

#include <memory>

// A tag handler: teaches wxHTML a tag of our own, <showcasegauge value=N>,
// which is shown as a real wxGauge embedded in the page. Handlers are
// collected in a "tags module" that registers itself with the parser.
TAG_HANDLER_BEGIN(SHOWCASEGAUGE, "SHOWCASEGAUGE")
TAG_HANDLER_PROC(tag)
{
    int value = 50;
    tag.GetParamAsInt("VALUE", &value);
    wxWindow* parent = m_WParser->GetWindowInterface()->GetHTMLWindow();
    auto* gauge = new wxGauge(parent, wxID_ANY, 100, wxDefaultPosition,
                              parent->FromDIP(wxSize(220, -1)));
    gauge->SetValue(value);
    // The cell owns the window and positions it during layout.
    m_WParser->GetContainer()->InsertCell(new wxHtmlWidgetCell(gauge));
    return false;  // the tag has no contents to parse
}
TAG_HANDLER_END(SHOWCASEGAUGE)

TAGS_MODULE_BEGIN(ShowcaseTags)
TAGS_MODULE_ADD(SHOWCASEGAUGE)
TAGS_MODULE_END(ShowcaseTags)

namespace {

using namespace wxshowcase;

// wxHtmlWindow chooses how to read a document from its MIME type, which for
// local files comes from the file type database of the system. Some systems
// call .html files "application/xhtml+xml", which the built-in HTML filter
// does not accept; this filter goes by the extension instead.
class HtmlByExtensionFilter : public wxHtmlFilter {
public:
    bool CanRead(const wxFSFile& file) const override
    {
        const wxString location = file.GetLocation().Lower();
        return location.EndsWith(".html") || location.EndsWith(".htm");
    }

    wxString ReadFile(const wxFSFile& file) const override
    {
        wxString contents;
        if (wxInputStream* stream = file.GetStream()) {
            wxStringOutputStream out(&contents, wxConvUTF8);
            stream->Read(out);
        }
        return contents;
    }
};

class HtmlPage : public wxPanel {
public:
    explicit HtmlPage(wxWindow* parent);

private:
    wxHtmlWindow* m_html = nullptr;
    std::unique_ptr<wxHtmlHelpController> m_help;
};

HtmlPage::HtmlPage(wxWindow* parent) : wxPanel(parent)
{
    // Make a picture available as "memory:showcase-logo.png". wxWidgets has
    // virtual file systems for memory, archives and the Internet; the
    // handlers were installed in App::OnInit().
    static bool registered = false;
    if (!registered) {
        wxHtmlWindow::AddFilter(new HtmlByExtensionFilter);  // owned by wxHTML
        const wxBitmapBundle logo =
            wxBitmapBundle::FromSVGFile(ui::DataPath("images/logo.svg"), wxSize(64, 64));
        if (logo.IsOk()) {
            wxMemoryFSHandler::AddFile("showcase-logo.png", logo.GetBitmap(wxSize(64, 64)),
                                       wxBITMAP_TYPE_PNG);
        }
        registered = true;
    }

    m_html = new wxHtmlWindow(this, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                              wxHW_SCROLLBAR_AUTO | wxBORDER_THEME);
    const wxString home = ui::DataPath("html/index.html");

    auto* location = ui::Note(this, wxString());
    const auto showLocation = [this, location] {
        location->SetLabel(wxString::Format("%s  -  %s", m_html->GetOpenedPageTitle(),
                                            m_html->GetOpenedPage()));
    };

    auto* bar = new wxBoxSizer(wxHORIZONTAL);
    auto* back = ui::ActionButton(this, "Back", [this, showLocation] {
        m_html->HistoryBack();
        showLocation();
    });
    auto* forward = ui::ActionButton(this, "Forward", [this, showLocation] {
        m_html->HistoryForward();
        showLocation();
    });
    bar->Add(back, ui::Cell());
    bar->Add(forward, ui::Cell());
    bar->Add(ui::ActionButton(this, "Home", [this, home, showLocation] {
                 m_html->LoadPage(home);
                 showLocation();
             }),
             ui::Cell());
    bar->Add(ui::ActionButton(this, "Page from a string", [this, showLocation] {
                 // No file needed: the HTML can come from anywhere.
                 m_html->SetPage(wxString::Format(
                     "<html><head><title>Generated</title></head><body>"
                     "<h2>Generated at %s</h2>"
                     "<p>This page was passed to <tt>wxHtmlWindow::SetPage()</tt> as a "
                     "string.</p></body></html>",
                     wxDateTime::Now().FormatISOTime()));
                 showLocation();
             }),
             ui::Cell());
    bar->AddStretchSpacer();
    bar->Add(ui::ActionButton(this, "Open the help book...", [this] {
                 if (!m_help) {
                     m_help = std::make_unique<wxHtmlHelpController>(wxGetTopLevelParent(this));
                     if (!m_help->AddBook(wxFileName(ui::DataPath("help/showcase.hhp")))) {
                         wxLogError("The help book data/help/showcase.hhp could not be opened.");
                         m_help.reset();
                         return;
                     }
                 }
                 m_help->DisplayContents();
             }),
             ui::Cell());
    // The history buttons are only enabled when there is somewhere to go.
    back->Bind(wxEVT_UPDATE_UI,
               [this](wxUpdateUIEvent& event) { event.Enable(m_html->HistoryCanBack()); });
    forward->Bind(wxEVT_UPDATE_UI,
                  [this](wxUpdateUIEvent& event) { event.Enable(m_html->HistoryCanForward()); });

    auto* sizer = new wxBoxSizer(wxVERTICAL);
    sizer->Add(bar, wxSizerFlags().Expand());
    sizer->Add(m_html, wxSizerFlags(1).Expand().Border(wxLEFT | wxRIGHT));
    sizer->Add(location, wxSizerFlags().Expand().Border());
    SetSizer(sizer);

    m_html->Bind(wxEVT_HTML_LINK_CLICKED, [this, showLocation](wxHtmlLinkEvent& event) {
        const wxString href = event.GetLinkInfo().GetHref();
        wxLogMessage("wxEVT_HTML_LINK_CLICKED: %s", href);
        if (href.StartsWith("http://") || href.StartsWith("https://")) {
            wxLaunchDefaultBrowser(href);  // not ours to display
        } else {
            event.Skip();  // the default handler follows the link
            CallAfter(showLocation);
        }
    });
    m_html->Bind(wxEVT_HTML_CELL_HOVER, [](wxHtmlCellEvent& event) {
        // The cell under the mouse; links carry their target.
        if (const wxHtmlLinkInfo* link = event.GetCell()->GetLink())
            wxLogStatus("Link to %s", link->GetHref());
        event.Skip();
    });

    if (!m_html->LoadPage(home))
        m_html->SetPage("<html><body><p>data/html/index.html was not found.</p></body></html>");
    showLocation();
}

WXSHOWCASE_PAGE(HtmlPage, core::category::kFrameworks, 50, "HTML and help",
                "The built-in HTML renderer with history, links, an image from the memory "
                "file system and a custom tag embedding a control, plus the HTML help viewer "
                "with contents, index and search.",
                "wxHtmlWindow", "wxHtmlLinkEvent", "wxHtmlCellEvent", "wxHtmlTagHandler",
                "wxHtmlFilter",
                "wxHtmlWidgetCell", "wxHtmlHelpController", "wxMemoryFSHandler",
                "wxFileSystem");

}  // namespace
