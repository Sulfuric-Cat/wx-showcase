#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/filename.h>
#include <wx/gauge.h>
#include <wx/log.h>
#include <wx/timer.h>

#if wxUSE_WEBREQUEST

#include <wx/webrequest.h>

#include <thread>
#include <vector>

namespace {

using namespace wxshowcase;

class WebRequestsPage : public wxPanel {
public:
    explicit WebRequestsPage(wxWindow* parent);
    ~WebRequestsPage() override;

private:
    void Start(bool toFile);
    void OnState(wxWebRequestEvent& event);
    void StartSync();
    void Append(const wxString& text) { m_output->AppendText(text + "\n"); }

    wxTextCtrl* m_url = nullptr;
    wxTextCtrl* m_output = nullptr;
    wxGauge* m_gauge = nullptr;
    wxButton* m_cancel = nullptr;
    wxWebRequest m_request;
    wxTimer m_timer;
    std::vector<std::thread> m_threads;
};

WebRequestsPage::WebRequestsPage(wxWindow* parent) : wxPanel(parent), m_timer(this)
{
    m_url = new wxTextCtrl(this, wxID_ANY, "https://www.wxwidgets.org/");
    m_output = ui::NewOutput(this, 16);
    m_gauge = new wxGauge(this, wxID_ANY, 100, wxDefaultPosition, FromDIP(wxSize(180, -1)));

    auto* bar = new wxWrapSizer(wxHORIZONTAL, wxREMOVE_LEADING_SPACES);
    bar->Add(ui::ActionButton(this, "GET", [this] { Start(false); }), ui::Cell());
    bar->Add(ui::ActionButton(this, "Download to a file", [this] { Start(true); }), ui::Cell());
    m_cancel = ui::ActionButton(this, "Cancel", [this] {
        if (m_request.IsOk())
            m_request.Cancel();
    });
    m_cancel->Disable();
    bar->Add(m_cancel, ui::Cell());
    bar->Add(ui::ActionButton(this, "GET from a thread (blocking API)", [this] { StartSync(); }),
             ui::Cell());
    bar->Add(m_gauge, ui::Cell());

    auto* urlRow = new wxBoxSizer(wxHORIZONTAL);
    urlRow->Add(ui::Label(this, "URL:"), ui::Cell());
    urlRow->Add(m_url, ui::Cell(1));

    auto* sizer = new wxBoxSizer(wxVERTICAL);
    sizer->Add(urlRow, wxSizerFlags().Expand());
    sizer->Add(bar, wxSizerFlags().Expand());
    sizer->Add(m_output, wxSizerFlags(1).Expand().Border(wxLEFT | wxRIGHT));
    sizer->Add(ui::Note(this, wxString::Format(
                                  "wxWebRequest uses WinHTTP, NSURLSession or libcurl; here: %s",
                                  wxWebSession::GetDefault().GetLibraryVersionInfo().ToString())),
               wxSizerFlags().Border());
    SetSizer(sizer);

    Bind(wxEVT_WEBREQUEST_STATE, &WebRequestsPage::OnState, this);
    Bind(wxEVT_TIMER, [this](wxTimerEvent&) {
        if (!m_request.IsOk())
            return;
        // The size is only known if the server announced it.
        const wxFileOffset expected = m_request.GetBytesExpectedToReceive();
        if (expected > 0)
            m_gauge->SetValue(static_cast<int>(m_request.GetBytesReceived() * 100 / expected));
        else
            m_gauge->Pulse();
    });
}

WebRequestsPage::~WebRequestsPage()
{
    if (m_request.IsOk() && m_request.GetState() == wxWebRequest::State_Active)
        m_request.Cancel();
    for (std::thread& thread : m_threads)
        thread.join();
}

void WebRequestsPage::Start(bool toFile)
{
    if (m_request.IsOk() && m_request.GetState() == wxWebRequest::State_Active) {
        Append("(a request is already in progress)");
        return;
    }
    // Requests are created by a session, which shares cookies, connections
    // and common headers between them. The events go to this window.
    m_request = wxWebSession::GetDefault().CreateRequest(this, m_url->GetValue());
    if (!m_request.IsOk()) {
        Append("(the request could not be created: is the URL valid?)");
        return;
    }
    m_request.SetHeader("Accept", "text/html, text/plain, */*");
    m_request.SetHeader("User-Agent", "wxWidgets-showcase");
    // The body can be kept in memory (the default), written to a temporary
    // file or handed over piece by piece.
    m_request.SetStorage(toFile ? wxWebRequest::Storage_File : wxWebRequest::Storage_Memory);

    Append(wxString::Format("GET %s", m_url->GetValue()));
    m_request.Start();  // returns at once; the result arrives as events
    m_cancel->Enable();
    m_timer.Start(100);
}

void WebRequestsPage::OnState(wxWebRequestEvent& event)
{
    switch (event.GetState()) {
        case wxWebRequest::State_Active:
            return;  // still running

        case wxWebRequest::State_Completed: {
            const wxWebResponse response = event.GetResponse();
            Append(wxString::Format("    %d %s", response.GetStatus(), response.GetStatusText()));
            Append(wxString::Format("    Content-Type: %s", response.GetContentType()));
            const wxString server = response.GetHeader("Server");
            if (!server.empty())
                Append("    Server: " + server);
            Append(wxString::Format("    %lld bytes received",
                                    static_cast<long long>(m_request.GetBytesReceived())));

            if (m_request.GetStorage() == wxWebRequest::Storage_File) {
                // The temporary file is deleted after this handler returns:
                // a real program would move it to its final place now.
                const wxString file = event.GetDataFile();
                Append(wxString::Format("    saved temporarily as %s (%s)", file,
                                        wxFileName(file).GetHumanReadableSize()));
            } else {
                wxString body = response.AsString();
                body.Replace("\r", "");
                if (body.length() > 600)
                    body = body.Left(600) + "\n    [...]";
                Append("    ---- beginning of the body ----\n" + body);
            }
            break;
        }
        case wxWebRequest::State_Failed:
            Append("    failed: " + event.GetErrorDescription());
            break;
        case wxWebRequest::State_Cancelled:
            Append("    cancelled");
            break;
        case wxWebRequest::State_Unauthorized:
            Append("    the server asks for credentials (see wxWebAuthChallenge)");
            break;
        default:
            break;
    }
    m_timer.Stop();
    m_gauge->SetValue(0);
    m_cancel->Disable();
    wxLogMessage("wxEVT_WEBREQUEST_STATE: request finished");
}

void WebRequestsPage::StartSync()
{
    // New in 3.3: a blocking interface for code that already runs in a
    // worker thread and has no use for events.
    const wxString url = m_url->GetValue();
    Append(wxString::Format("GET %s (in a worker thread)", url));
    m_threads.emplace_back([this, url] {
        wxWebRequestSync request = wxWebSessionSync::GetDefault().CreateRequest(url);
        wxString summary;
        if (!request.IsOk()) {
            summary = "    the request could not be created";
        } else {
            const auto result = request.Execute();  // returns when it is over
            if (!result) {
                summary = "    failed: " + result.error;
            } else {
                const wxWebResponse response = request.GetResponse();
                summary = wxString::Format("    %d %s, %lld bytes (blocking API)",
                                           response.GetStatus(), response.GetStatusText(),
                                           static_cast<long long>(request.GetBytesReceived()));
            }
        }
        // Back to the main thread to show the result.
        CallAfter([this, summary] { Append(summary); });
    });
}

}  // namespace

#else  // !wxUSE_WEBREQUEST

namespace {

using namespace wxshowcase;

class WebRequestsPage : public ui::UnavailablePage {
public:
    explicit WebRequestsPage(wxWindow* parent)
        : UnavailablePage(parent, "wxWebRequest",
                          "wxWidgets was built without wxUSE_WEBREQUEST; on Linux this needs "
                          "the libcurl development files.")
    {
    }
};

}  // namespace

#endif  // wxUSE_WEBREQUEST

namespace {

WXSHOWCASE_PAGE(WebRequestsPage, wxshowcase::core::category::kConcurrency, 30, "Web requests",
                "HTTP(S) requests without blocking the interface: headers, progress, "
                "cancellation, the response in memory or in a file, and the blocking variant "
                "for worker threads.",
                "wxWebRequest", "wxWebSession", "wxWebResponse", "wxWebRequestEvent",
                "wxWebRequestSync", "wxWebSessionSync");

}  // namespace
