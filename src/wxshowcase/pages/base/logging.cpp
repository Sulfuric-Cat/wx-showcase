#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/checkbox.h>
#include <wx/debug.h>
#include <wx/debugrpt.h>
#include <wx/ffile.h>
#include <wx/filename.h>
#include <wx/frame.h>
#include <wx/log.h>
#include <wx/utils.h>

#include <cerrno>
#include <memory>

// Messages logged in this file belong to this component; a log target can
// treat each component differently.
#define wxLOG_COMPONENT "showcase/logging"

namespace {

using namespace wxshowcase;

const char kTraceMask[] = "showcase-trace";

// A log target written by the program. wxLogInterposer installs itself in
// front of the target that was active before and passes every message on to
// it; what the class itself does with a message is decided by overriding
// DoLogTextAtLevel() (or DoLogText(), or DoLogRecord() for full control).
class CountingLog : public wxLogInterposer {
public:
    int errors = 0, warnings = 0, others = 0;

protected:
    void DoLogTextAtLevel(wxLogLevel level, const wxString&) override
    {
        if (level <= wxLOG_Error)
            ++errors;
        else if (level == wxLOG_Warning)
            ++warnings;
        else
            ++others;
    }
};

// Changes how the lines look: "[level] component: message".
class TaggedFormatter : public wxLogFormatter {
public:
    wxString Format(wxLogLevel level, const wxString& message,
                    const wxLogRecordInfo& info) const override
    {
        static const char* const names[] = {"fatal", "error", "warning", "message", "status",
                                            "info", "debug", "trace"};
        return wxString::Format("[%s] %s: %s", level <= wxLOG_Trace ? names[level] : "user",
                                info.component ? info.component : "?", message);
    }
};

void LoggingAssertHandler(const wxString& file, int line, const wxString& function,
                          const wxString& condition, const wxString& message)
{
    wxLogWarning("Assertion \"%s\" failed in %s() at %s:%d: %s", condition, function,
                 wxFileName(file).GetFullName(), line, message);
}

class LoggingPage : public ui::DemoPage {
public:
    explicit LoggingPage(wxWindow* parent);
    ~LoggingPage() override;

private:
    wxLog* PaneTarget() const;
    void RemoveTargets(const wxLog* last);

    // Both install themselves as the active target, in front of the one
    // that was active before: together with it they form a chain.
    CountingLog* m_counter = nullptr;
    wxLogWindow* m_logWindow = nullptr;
    wxLogFormatter* m_defaultFormatter = nullptr;
    wxStaticText* m_counts = nullptr;
    wxCheckBox* m_countBox = nullptr;
};

// The target writing to the Log pane: the last link of the chain.
wxLog* LoggingPage::PaneTarget() const
{
    wxLog* target = wxLog::GetActiveTarget();
    while (auto* chain = dynamic_cast<wxLogChain*>(target))
        target = chain->GetOldLog();
    return target;
}

// Deletes the targets this page installed, starting with the active one and
// stopping after "last" (or when none of ours is left, if "last" is null).
// A chained target can only be removed from the front: its destructor makes
// the next one active again.
void LoggingPage::RemoveTargets(const wxLog* last)
{
    for (;;) {
        const wxLog* active = wxLog::GetActiveTarget();
        if (active == m_counter && m_counter) {
            delete m_counter;
            m_counter = nullptr;
            m_countBox->SetValue(false);
        } else if (active == m_logWindow && m_logWindow) {
            delete m_logWindow;  // also closes its frame
            m_logWindow = nullptr;
        } else {
            return;
        }
        if (active == last)
            return;
    }
}

LoggingPage::LoggingPage(wxWindow* parent) : DemoPage(parent)
{
    AddNote("Everything logged anywhere in this program ends up in the Log pane below, because "
            "the main window installed a wxLogTextCtrl as the active log target.");

    const auto add = [](wxStaticBoxSizer* section, const wxString& label,
                            std::function<void()> action) {
        section->Add(ui::ActionButton(Box(section), label, std::move(action)), ui::Cell());
    };

    // --- Levels --------------------------------------------------------------
    auto* levels = AddSection("The logging functions, by level", wxHORIZONTAL);
    add(levels, "wxLogError", [] { wxLogError("Something failed (an error)."); });
    add(levels, "wxLogWarning", [] { wxLogWarning("Something looks wrong (a warning)."); });
    add(levels, "wxLogMessage", [] { wxLogMessage("Something happened (a message)."); });
    add(levels, "wxLogStatus", [this] {
        // Goes to the status bar of the given frame.
        wxLogStatus(wxDynamicCast(wxGetTopLevelParent(this), wxFrame),
                    "wxLogStatus() writes to the status bar");
    });
    add(levels, "wxLogSysError", [] {
        // Appends the description of the last system error.
        errno = ENOENT;
        wxLogSysError("Opening the file failed");
    });
    add(levels, "wxLogDebug", [] {
        // wxLogDebug() does nothing at all when wxDEBUG_LEVEL is 0.
        wxLogDebug("wxLogDebug() is only active in builds with debugging enabled.");
        if (!wxDEBUG_LEVEL)
            wxLogMessage("wxLogDebug() is compiled out of this build.");
    });

    // --- Filtering -----------------------------------------------------------
    auto* filtering = AddSection("Filtering: verbosity, levels and trace masks", wxHORIZONTAL);
    auto* verbose = new wxCheckBox(Box(filtering), wxID_ANY, "Verbose");
    verbose->Bind(wxEVT_CHECKBOX,
                  [](wxCommandEvent& event) { wxLog::SetVerbose(event.IsChecked()); });
    filtering->Add(verbose, ui::Cell());
    add(filtering, "wxLogVerbose", [] {
        wxLogVerbose("A detail only shown when \"Verbose\" is ticked.");
    });
    auto* warningsOnly = new wxCheckBox(Box(filtering), wxID_ANY, "Warnings and errors only");
    warningsOnly->Bind(wxEVT_CHECKBOX, [](wxCommandEvent& event) {
        wxLog::SetLogLevel(event.IsChecked() ? wxLOG_Warning : wxLOG_Max);
    });
    filtering->Add(warningsOnly, ui::Cell());
    auto* trace = new wxCheckBox(Box(filtering), wxID_ANY, "Enable the trace mask");
    trace->Bind(wxEVT_CHECKBOX, [](wxCommandEvent& event) {
        if (event.IsChecked())
            wxLog::AddTraceMask(kTraceMask);
        else
            wxLog::RemoveTraceMask(kTraceMask);
    });
    filtering->Add(trace, ui::Cell());
    add(filtering, "wxLogTrace", [] {
        // Since 3.4 the arguments are not even evaluated while the mask is off.
        wxLogTrace(kTraceMask, "A trace message for the mask \"%s\".", kTraceMask);
    });
    add(filtering, "wxLogNull", [] {
        wxLogMessage("Before the wxLogNull object");
        {
            const wxLogNull noLog;  // suppresses everything in its scope
            wxLogError("This error is never seen.");
        }
        wxLogMessage("After it; the error in between was suppressed");
    });

    // --- Targets -------------------------------------------------------------
    auto* targets = AddSection("Log targets: where the messages go", wxHORIZONTAL);
    add(targets, "Show a wxLogWindow", [this] {
        // A log window is also a link in the chain: it shows the messages
        // in a frame of its own and passes them on to the previous target.
        if (!m_logWindow)
            m_logWindow = new wxLogWindow(wxGetTopLevelParent(this), "wxLogWindow", false);
        m_logWindow->Show();
        wxLogMessage("This line is in both the Log pane and the log window");
    });
    add(targets, "Errors in a dialog (wxLogGui)", [] {
        // The default target of GUI programs collects messages and shows
        // them in a dialog; use it for the next three messages only.
        wxLog* const previous = wxLog::SetActiveTarget(new wxLogGui);
        wxLogError("The file \"report.txt\" could not be saved.");
        wxLogError("The disk is full.");
        wxLogWarning("Several messages are shown together, with details.");
        wxLog::FlushActive();  // shows the dialog now
        delete wxLog::SetActiveTarget(previous);
    });
    add(targets, "Log to a file", [] {
        const wxString path = wxFileName::CreateTempFileName("wxshowcase-log");
        {
            wxFFile file(path, "w");
            // wxLogStderr writes to any FILE*, not only to stderr.
            wxLog* const previous = wxLog::SetActiveTarget(new wxLogStderr(file.fp()));
            wxLogMessage("First line written to the file");
            wxLogWarning("Second line written to the file");
            delete wxLog::SetActiveTarget(previous);
        }
        wxString contents;
        wxFFile(path).ReadAll(&contents);
        wxRemoveFile(path);
        wxLogMessage("The log file contained:\n%s", contents.Strip(wxString::trailing));
    });
    m_countBox = new wxCheckBox(Box(targets), wxID_ANY, "Count the messages");
    m_counts = ui::Label(Box(targets), wxString());
    m_countBox->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& event) {
        if (event.IsChecked())
            m_counter = new CountingLog;  // installs itself in front of the others
        else
            RemoveTargets(m_counter);     // and whatever was installed after it
    });
    m_counts->Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& event) {
        event.SetText(m_counter ? wxString::Format("errors: %d, warnings: %d, others: %d",
                                                   m_counter->errors, m_counter->warnings,
                                                   m_counter->others)
                                : wxString());
    });
    targets->Add(m_countBox, ui::Cell());
    targets->Add(m_counts, ui::Cell());

    // --- Formatting ----------------------------------------------------------
    auto* format = AddSection("wxLogFormatter: how the lines look", wxHORIZONTAL);
    auto* tagged = new wxCheckBox(Box(format), wxID_ANY,
                                  "Use \"[level] component: message\" in the Log pane");
    tagged->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& event) {
        // The formatter belongs to the target that produces the text.
        wxLog* target = PaneTarget();
        if (event.IsChecked()) {
            // SetFormatter() returns the previous formatter, which we keep.
            m_defaultFormatter = target->SetFormatter(new TaggedFormatter);
        } else if (m_defaultFormatter) {
            delete target->SetFormatter(m_defaultFormatter);
            m_defaultFormatter = nullptr;
        }
        wxLogMessage("The format was changed");
    });
    format->Add(tagged, ui::Cell());

    // --- Assertions and reports ----------------------------------------------
    auto* debugging = AddSection("Assertions and debug reports", wxHORIZONTAL);
    add(debugging, "Fail a wxASSERT_MSG", [] {
#if wxDEBUG_LEVEL
        // Replace the dialog normally shown by a handler writing to the log.
        const wxAssertHandler_t previous = wxSetAssertHandler(LoggingAssertHandler);
        const int answer = 41;
        wxASSERT_MSG(answer == 42, "the answer should be 42");
        wxSetAssertHandler(previous);
#else
        wxLogMessage("Assertions are compiled out of this build (wxDEBUG_LEVEL is 0).");
#endif
    });
    add(debugging, "wxCHECK_MSG", [] {
        const auto half = [](int value) {
            // Unlike wxASSERT, wxCHECK also returns in release builds.
            wxCHECK_MSG(value % 2 == 0, -1, "half() needs an even number");
            return value / 2;
        };
#if wxDEBUG_LEVEL
        const wxAssertHandler_t previous = wxSetAssertHandler(LoggingAssertHandler);
#endif
        wxLogMessage("half(7) returned %d", half(7));
#if wxDEBUG_LEVEL
        wxSetAssertHandler(previous);
#endif
    });
#if wxUSE_DEBUGREPORT
    add(debugging, "Create a debug report", [] {
        // What a program would send to its developers after a crash: a ZIP
        // file with the stack trace, system information and custom files.
        wxDebugReportCompress report;
        if (!report.IsOk()) {
            wxLogError("The debug report could not be created.");
            return;
        }
        report.AddCurrentContext();
        report.AddText("notes.txt", "Added by the showcase.\n", "Notes of the program");
        if (wxDebugReportPreviewStd().Show(report) && report.Process()) {
            wxLogMessage("Debug report written to %s", report.GetCompressedFileName());
            report.Reset();  // keep the files instead of deleting them
        } else {
            wxLogMessage("Debug report cancelled");
        }
    });
#endif
}

LoggingPage::~LoggingPage()
{
    // Leave logging as the page found it.
    RemoveTargets(nullptr);
    if (m_defaultFormatter)
        delete PaneTarget()->SetFormatter(m_defaultFormatter);
    wxLog::SetVerbose(false);
    wxLog::SetLogLevel(wxLOG_Max);
    wxLog::RemoveTraceMask(kTraceMask);
}

WXSHOWCASE_PAGE(LoggingPage, core::category::kBase, 80, "Logging and debugging",
                "The log functions and levels, filtering, log targets (window, dialog, file, "
                "a custom one), custom formatting, assertions with a replaceable handler and "
                "debug reports.",
                "wxLog", "wxLogWindow", "wxLogGui", "wxLogStderr", "wxLogNull",
                "wxLogInterposer", "wxLogFormatter", "wxLogRecordInfo", "wxDebugReport",
                "wxDebugReportCompress");

}  // namespace
