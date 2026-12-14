#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/log.h>
#include <wx/process.h>
#include <wx/stdpaths.h>
#include <wx/timer.h>
#include <wx/txtstrm.h>
#include <wx/utils.h>

namespace {

using namespace wxshowcase;

// Commands that exist on the platform the program was built for.
#ifdef __WINDOWS__
const char kListCommand[] = "cmd /c dir";
const char kSlowCommand[] =
    "cmd /c \"for /L %i in (1,1,5) do @(echo tick %i & ping -n 2 127.0.0.1 > nul)\"";
const char kEnvCommand[] = "cmd /c echo %SHOWCASE_GREETING% from %CD%";
#else
const char kListCommand[] = "ls -la";
const char kSlowCommand[] = "sh -c 'for i in 1 2 3 4 5; do echo tick $i; sleep 1; done'";
const char kEnvCommand[] = "sh -c 'echo $SHOWCASE_GREETING from $PWD'";
#endif

class ProcessesPage : public wxPanel {
public:
    explicit ProcessesPage(wxWindow* parent);
    ~ProcessesPage() override;

private:
    void RunSync();
    void RunAsync();
    void ReadAvailable();
    void Append(const wxString& text) { m_output->AppendText(text + "\n"); }

    wxTextCtrl* m_command = nullptr;
    wxTextCtrl* m_output = nullptr;
    wxButton* m_kill = nullptr;
    wxProcess* m_process = nullptr;  // deletes itself, see OnTerminate
    long m_pid = 0;
    wxTimer m_timer;
};

ProcessesPage::ProcessesPage(wxWindow* parent) : wxPanel(parent), m_timer(this)
{
    m_command = new wxTextCtrl(this, wxID_ANY, kListCommand);
    m_command->SetFont(ui::MonospaceFont());
    m_output = ui::NewOutput(this, 16);

    auto* bar = new wxWrapSizer(wxHORIZONTAL, wxREMOVE_LEADING_SPACES);
    bar->Add(ui::ActionButton(this, "Run and wait", [this] { RunSync(); }), ui::Cell());
    bar->Add(ui::ActionButton(this, "Run a slow command in the background", [this] { RunAsync(); }),
             ui::Cell());
    m_kill = ui::ActionButton(this, "Terminate it", [this] {
        if (!m_pid)
            return;
        // Asks politely; wxSIGKILL would not give the process a chance.
        const wxKillError error = wxProcess::Kill(static_cast<int>(m_pid), wxSIGTERM,
                                                  wxKILL_CHILDREN);
        Append(error == wxKILL_OK ? "(termination requested)" : "(the process could not be "
                                                               "terminated)");
    });
    m_kill->Disable();
    bar->Add(m_kill, ui::Cell());
    bar->Add(ui::ActionButton(this, "Environment and working directory", [this] {
                 // wxExecuteEnv gives the child its own environment and
                 // working directory without changing ours.
                 wxExecuteEnv env;
                 wxGetEnvMap(&env.env);
                 env.env["SHOWCASE_GREETING"] = "Hello";
                 env.cwd = wxStandardPaths::Get().GetTempDir();
                 wxArrayString output;
                 wxExecute(kEnvCommand, output, wxEXEC_SYNC, &env);
                 Append(wxString("$ ") + kEnvCommand);
                 for (const wxString& line : output)
                     Append(line);

                 // The environment of this process itself.
                 wxSetEnv("SHOWCASE_VARIABLE", "42");
                 wxString value;
                 wxGetEnv("SHOWCASE_VARIABLE", &value);
                 Append(wxString::Format("wxSetEnv/wxGetEnv in this process: %s", value));
                 wxUnsetEnv("SHOWCASE_VARIABLE");
             }),
             ui::Cell());
    bar->Add(ui::ActionButton(this, "Clear", [this] { m_output->Clear(); }), ui::Cell());

    auto* sizer = new wxBoxSizer(wxVERTICAL);
    auto* commandRow = new wxBoxSizer(wxHORIZONTAL);
    commandRow->Add(ui::Label(this, "Command:"), ui::Cell());
    commandRow->Add(m_command, ui::Cell(1));
    sizer->Add(commandRow, wxSizerFlags().Expand());
    sizer->Add(bar, wxSizerFlags().Expand());
    sizer->Add(m_output, wxSizerFlags(1).Expand().Border(wxLEFT | wxRIGHT | wxBOTTOM));
    SetSizer(sizer);

    // The process object sends this event to us when the child exits.
    Bind(wxEVT_END_PROCESS, [this](wxProcessEvent& event) {
        ReadAvailable();
        Append(wxString::Format("(process %d ended with exit code %d)", event.GetPid(),
                                event.GetExitCode()));
        wxLogMessage("wxEVT_END_PROCESS: pid %d, exit code %d", event.GetPid(),
                     event.GetExitCode());
        m_timer.Stop();
        delete m_process;
        m_process = nullptr;
        m_pid = 0;
        m_kill->Disable();
    });
    Bind(wxEVT_TIMER, [this](wxTimerEvent&) { ReadAvailable(); });
}

ProcessesPage::~ProcessesPage()
{
    if (m_process) {
        // Don't leave a child behind, and don't let it notify a dead window.
        m_process->Detach();
        wxProcess::Kill(static_cast<int>(m_pid), wxSIGKILL, wxKILL_CHILDREN);
    }
}

void ProcessesPage::RunSync()
{
    const wxString command = m_command->GetValue();
    Append("$ " + command);

    // The simplest form: wait for the program and collect what it printed.
    wxArrayString output, errors;
    const wxBusyCursor busy;
    const long code = wxExecute(command, output, errors, wxEXEC_SYNC | wxEXEC_NODISABLE);
    if (code == -1) {
        Append("(the command could not be started)");
        return;
    }
    for (const wxString& line : output)
        Append(line);
    for (const wxString& line : errors)
        Append("stderr: " + line);
    Append(wxString::Format("(exit code %ld, %zu lines of output)", code, output.size()));
}

void ProcessesPage::RunAsync()
{
    if (m_process) {
        Append("(a background process is already running)");
        return;
    }
    // With a redirected wxProcess the program keeps running and reads the
    // output of the child as it arrives.
    m_process = new wxProcess(this);
    m_process->Redirect();
    m_pid = wxExecute(kSlowCommand, wxEXEC_ASYNC, m_process);
    if (!m_pid) {
        Append("(the command could not be started)");
        delete m_process;
        m_process = nullptr;
        return;
    }
    Append(wxString::Format("$ %s\n(started as process %ld; the window stays responsive)",
                            kSlowCommand, m_pid));
    m_kill->Enable();
    m_timer.Start(100);
}

void ProcessesPage::ReadAvailable()
{
    if (!m_process)
        return;
    // Read only while data is available, so as never to block.
    if (wxInputStream* input = m_process->GetInputStream()) {
        wxTextInputStream text(*input);
        while (m_process->IsInputAvailable()) {
            const wxString line = text.ReadLine();
            if (!line.empty() || !input->Eof())
                Append(line);
        }
    }
    if (wxInputStream* errors = m_process->GetErrorStream()) {
        wxTextInputStream text(*errors);
        while (m_process->IsErrorAvailable()) {
            const wxString line = text.ReadLine();
            if (!line.empty() || !errors->Eof())
                Append("stderr: " + line);
        }
    }
}

WXSHOWCASE_PAGE(ProcessesPage, core::category::kBase, 100, "Processes",
                "Running other programs: waiting for the output, running in the background "
                "with the output read as it comes and a notification at the end, terminating, "
                "and passing an environment and a working directory.",
                "wxProcess", "wxProcessEvent", "wxExecuteEnv", "wxTextInputStream");

}  // namespace
