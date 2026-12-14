#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/filesys.h>
#include <wx/log.h>

#if wxUSE_WEBVIEW

#include <wx/webview.h>

namespace {

using namespace wxshowcase;

// A page shown without any network access. Its button talks to the C++
// side through the message handler registered as "showcase".
const char kLocalPage[] = R"html(<!DOCTYPE html>
<html>
<head>
<meta charset="utf-8">
<title>Local page</title>
<style>
  body { font-family: system-ui, sans-serif; margin: 2em; color-scheme: light dark; }
  h1 { color: #2980b9; }
  button { font-size: 1em; padding: 0.4em 1em; }
  code { background: rgba(128, 128, 128, 0.2); padding: 0 0.3em; }
  #clock { font-variant-numeric: tabular-nums; }
</style>
</head>
<body>
<h1>wxWebView</h1>
<p>This is the web engine of the platform (WebView2, WKWebView or WebKitGTK) embedded in
a window: unlike wxHtmlWindow it supports CSS and JavaScript. The time below is updated by
a script: <b id="clock"></b></p>
<p><button onclick="window.showcase.postMessage('Hello from JavaScript, it is ' + new Date().toLocaleTimeString())">
Send a message to C++</button></p>
<p>The page was given to the control as a string with <code>SetPage()</code>. Type an
address above to load a page from the Internet.</p>
<script>
  function tick() { document.getElementById('clock').textContent = new Date().toLocaleTimeString(); }
  tick(); setInterval(tick, 1000);
</script>
</body>
</html>
)html";

class WebViewPage : public wxPanel {
public:
    explicit WebViewPage(wxWindow* parent);

private:
    void LoadLocalPage()
    {
        // The second argument is the URL relative links are resolved against.
        m_web->SetPage(wxString::FromUTF8(kLocalPage),
                       wxFileSystem::FileNameToURL(ui::DataDir()) + "/");
    }

    wxWebView* m_web = nullptr;
    wxTextCtrl* m_url = nullptr;
};

WebViewPage::WebViewPage(wxWindow* parent) : wxPanel(parent)
{
    auto* sizer = new wxBoxSizer(wxVERTICAL);

    if (!wxWebView::IsBackendAvailable(wxWebViewBackendDefault)) {
        sizer->Add(ui::Note(this, "The web engine this build of wxWidgets uses is not "
                                  "installed on this system."),
                   wxSizerFlags().Border());
        SetSizer(sizer);
        return;
    }

    m_web = wxWebView::New(this, wxID_ANY);
    // JavaScript calls window.showcase.postMessage(...) to reach us.
    m_web->AddScriptMessageHandler("showcase");

    m_url = new wxTextCtrl(this, wxID_ANY, wxString(), wxDefaultPosition, wxDefaultSize,
                           wxTE_PROCESS_ENTER);
    m_url->SetHint("https://...");
    const auto go = [this] {
        wxString url = m_url->GetValue().Strip(wxString::both);
        if (url.empty())
            return;
        if (!url.Contains("://"))
            url.Prepend("https://");
        m_web->LoadURL(url);
    };
    m_url->Bind(wxEVT_TEXT_ENTER, [go](wxCommandEvent&) { go(); });

    auto* bar = new wxBoxSizer(wxHORIZONTAL);
    const auto addButton = [&](const wxString& label, std::function<void()> action,
                               std::function<bool()> enabled = nullptr) {
        auto* button = new wxButton(this, wxID_ANY, label, wxDefaultPosition, wxDefaultSize,
                                    wxBU_EXACTFIT);
        button->Bind(wxEVT_BUTTON, [action](wxCommandEvent&) { action(); });
        if (enabled) {
            button->Bind(wxEVT_UPDATE_UI,
                         [enabled](wxUpdateUIEvent& event) { event.Enable(enabled()); });
        }
        bar->Add(button, wxSizerFlags().CentreVertical().Border(wxLEFT));
    };
    addButton("Back", [this] { m_web->GoBack(); }, [this] { return m_web->CanGoBack(); });
    addButton("Forward", [this] { m_web->GoForward(); }, [this] { return m_web->CanGoForward(); });
    addButton("Reload", [this] { m_web->Reload(); });
    addButton("Stop", [this] { m_web->Stop(); }, [this] { return m_web->IsBusy(); });
    bar->Add(m_url, wxSizerFlags(1).CentreVertical().Border(wxLEFT));
    addButton("Go", go);
    addButton("Local page", [this] { LoadLocalPage(); });
    addButton("Run a script", [this] {
        // The result arrives later in a wxEVT_WEBVIEW_SCRIPT_RESULT event.
        m_web->RunScriptAsync("document.title + ' (' + document.links.length + ' links, ' + "
                              "navigator.userAgent.length + ' characters of user agent)'");
    });
    addButton("Zoom +", [this] { m_web->SetZoomFactor(m_web->GetZoomFactor() * 1.25f); });
    addButton("Zoom -", [this] { m_web->SetZoomFactor(m_web->GetZoomFactor() / 1.25f); });

    const wxVersionInfo version = wxWebView::GetBackendVersionInfo();
    sizer->Add(bar, wxSizerFlags().Expand().Border(wxTOP | wxRIGHT));
    sizer->Add(m_web, wxSizerFlags(1).Expand().Border());
    sizer->Add(ui::Note(this, wxString::Format("Backend: %s", version.ToString())),
               wxSizerFlags().Border(wxLEFT | wxRIGHT | wxBOTTOM));
    SetSizer(sizer);

    m_web->Bind(wxEVT_WEBVIEW_NAVIGATING, [](wxWebViewEvent& event) {
        // event.Veto() here would cancel the navigation.
        wxLogMessage("wxEVT_WEBVIEW_NAVIGATING: %s", event.GetURL());
    });
    m_web->Bind(wxEVT_WEBVIEW_LOADED, [this](wxWebViewEvent& event) {
        wxLogMessage("wxEVT_WEBVIEW_LOADED: %s", event.GetURL());
        if (event.GetURL().StartsWith("http"))
            m_url->ChangeValue(event.GetURL());
    });
    m_web->Bind(wxEVT_WEBVIEW_ERROR, [](wxWebViewEvent& event) {
        wxLogWarning("wxEVT_WEBVIEW_ERROR: %s (%s)", event.GetURL(), event.GetString());
    });
    m_web->Bind(wxEVT_WEBVIEW_TITLE_CHANGED, [](wxWebViewEvent& event) {
        wxLogMessage("wxEVT_WEBVIEW_TITLE_CHANGED: \"%s\"", event.GetString());
    });
    m_web->Bind(wxEVT_WEBVIEW_NEWWINDOW, [this](wxWebViewEvent& event) {
        // Links wanting a new window are opened in this one.
        m_web->LoadURL(event.GetURL());
    });
    m_web->Bind(wxEVT_WEBVIEW_SCRIPT_MESSAGE_RECEIVED, [](wxWebViewEvent& event) {
        wxLogMessage("Message from the page via \"%s\": %s", event.GetMessageHandler(),
                     event.GetString());
    });
    m_web->Bind(wxEVT_WEBVIEW_SCRIPT_RESULT, [](wxWebViewEvent& event) {
        if (event.IsError())
            wxLogWarning("The script failed: %s", event.GetString());
        else
            wxLogMessage("Script result: %s", event.GetString());
    });

    LoadLocalPage();
}

}  // namespace

#else  // !wxUSE_WEBVIEW

namespace {

using namespace wxshowcase;

class WebViewPage : public ui::UnavailablePage {
public:
    explicit WebViewPage(wxWindow* parent)
        : UnavailablePage(parent, "wxWebView",
                          "wxWidgets was built without wxUSE_WEBVIEW; on Linux this needs the "
                          "WebKitGTK development files.")
    {
    }
};

}  // namespace

#endif  // wxUSE_WEBVIEW

namespace {

WXSHOWCASE_PAGE(WebViewPage, wxshowcase::core::category::kFrameworks, 60, "Web view",
                "The web engine of the platform in a window: navigation, a page loaded from a "
                "string, running JavaScript from C++ and receiving messages from JavaScript.",
                "wxWebView", "wxWebViewEvent");

}  // namespace
