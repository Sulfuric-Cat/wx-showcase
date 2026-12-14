#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/app.h>
#include <wx/checkbox.h>
#include <wx/gauge.h>
#include <wx/listbox.h>
#include <wx/log.h>
#include <wx/stopwatch.h>
#include <wx/timer.h>
#include <wx/uiaction.h>

namespace {

using namespace wxshowcase;

class TimersPage : public ui::DemoPage {
public:
    explicit TimersPage(wxWindow* parent);

private:
    void OnIdle(wxIdleEvent& event);
    void RunSimulation();

    wxTimer m_ticker;
    wxTimer m_oneShot;
    wxStopWatch m_stopWatch;
    wxStaticText* m_tickLabel = nullptr;
    long m_ticks = 0;
    long m_lastTick = 0;

    // Idle-time computation.
    wxCheckBox* m_idleWork = nullptr;
    wxStaticText* m_primeLabel = nullptr;
    long m_candidate = 2;
    long m_primes = 0;
    long m_largest = 0;

    // UI automation targets.
    wxTextCtrl* m_simText = nullptr;
    wxButton* m_simButton = nullptr;
    wxListBox* m_simList = nullptr;
};

TimersPage::TimersPage(wxWindow* parent) : DemoPage(parent), m_ticker(this), m_oneShot(this)
{
    // --- Timers ------------------------------------------------------------
    auto* timers = AddSection("wxTimer and wxStopWatch", wxHORIZONTAL);
    m_tickLabel = ui::Label(Box(timers), "Stopped");
    m_tickLabel->SetMinSize(FromDIP(wxSize(330, -1)));
    timers->Add(ui::ActionButton(Box(timers), "Start a 250 ms timer", [this] {
                    m_ticks = 0;
                    m_stopWatch.Start();
                    m_lastTick = 0;
                    m_ticker.Start(250);
                }),
                ui::Cell());
    timers->Add(ui::ActionButton(Box(timers), "Stop", [this] {
                    m_ticker.Stop();
                    m_tickLabel->SetLabel("Stopped");
                }),
                ui::Cell());
    timers->Add(ui::ActionButton(Box(timers), "One shot in 2 s", [this] {
                    wxLogMessage("One-shot timer started");
                    m_oneShot.StartOnce(2000);
                }),
                ui::Cell());
    timers->Add(m_tickLabel, ui::Cell());

    // Each timer has an ID, which tells the events apart.
    Bind(wxEVT_TIMER, [this](wxTimerEvent&) {
        ++m_ticks;
        // Timers are not exact: the stop watch shows the real intervals.
        const long now = m_stopWatch.Time();
        m_tickLabel->SetLabel(wxString::Format("Tick %ld after %ld ms (%+ld ms from the ideal)",
                                               m_ticks, now - m_lastTick,
                                               now - m_ticks * 250));
        m_lastTick = now;
    }, m_ticker.GetId());
    Bind(wxEVT_TIMER, [](wxTimerEvent&) { wxLogMessage("The one-shot timer fired"); },
         m_oneShot.GetId());

    // --- Idle events -------------------------------------------------------
    auto* idle = AddSection("wxIdleEvent: work done while there is nothing else to do",
                            wxHORIZONTAL);
    m_idleWork = new wxCheckBox(Box(idle), wxID_ANY, "Look for prime numbers in idle time");
    m_primeLabel = ui::Label(Box(idle), "No prime found yet");
    idle->Add(m_idleWork, ui::Cell());
    idle->Add(m_primeLabel, ui::Cell());
    Bind(wxEVT_IDLE, &TimersPage::OnIdle, this);
    // Idle events are only sent after other events were processed; when the
    // check box is ticked, something has to start the first one.
    m_idleWork->Bind(wxEVT_CHECKBOX, [](wxCommandEvent&) { wxWakeUpIdle(); });

    // --- Long tasks in the main thread -------------------------------------
    auto* yielding = AddSection("Keeping the interface alive during a long task", wxHORIZONTAL);
    auto* gauge = new wxGauge(Box(yielding), wxID_ANY, 100, wxDefaultPosition,
                              FromDIP(wxSize(200, -1)));
    yielding->Add(ui::ActionButton(Box(yielding), "3 seconds of work with wxSafeYield()",
                                   [this, gauge] {
                                       const wxStopWatch watch;
                                       for (int i = 1; i <= 100; ++i) {
                                           wxMilliSleep(30);  // a slice of the work
                                           gauge->SetValue(i);
                                           // Lets the windows repaint, but keeps
                                           // user input away during the loop.
                                           wxSafeYield(wxGetTopLevelParent(this), true);
                                       }
                                       wxLogMessage("The task took %ld ms", watch.Time());
                                       gauge->SetValue(0);
                                   }),
                  ui::Cell());
    yielding->Add(gauge, ui::Cell());
    yielding->Add(ui::Note(Box(yielding), "(threads are usually the better tool)"), ui::Cell());

    // --- UI automation -----------------------------------------------------
    auto* automation = AddSection("wxUIActionSimulator: generating real keyboard and mouse input");
    auto* row = new wxBoxSizer(wxHORIZONTAL);
    m_simText = new wxTextCtrl(Box(automation), wxID_ANY, wxString(), wxDefaultPosition,
                               FromDIP(wxSize(220, -1)));
    m_simButton = new wxButton(Box(automation), wxID_ANY, "Target button");
    m_simList = new wxListBox(Box(automation), wxID_ANY, wxDefaultPosition,
                              FromDIP(wxSize(160, 80)));
    for (int i = 1; i <= 30; ++i)
        m_simList->Append(wxString::Format("Line %d", i));
    m_simButton->Bind(wxEVT_BUTTON, [](wxCommandEvent&) {
        wxLogMessage("The target button received a click");
    });
    row->Add(ui::ActionButton(Box(automation), "Run the simulation", [this] { RunSimulation(); }),
             ui::Cell());
    row->Add(m_simText, ui::Cell());
    row->Add(m_simButton, ui::Cell());
    row->Add(m_simList, ui::Cell());
    automation->Add(row);
    automation->Add(ui::Note(Box(automation),
                             "Types into the text field, clicks the button and turns the mouse "
                             "wheel over the list (MouseWheel() is new in 3.4).\nThe mouse "
                             "pointer really moves; some systems, such as Wayland, do not allow "
                             "this."),
                    wxSizerFlags().Border(wxLEFT | wxRIGHT | wxBOTTOM));
}

void TimersPage::OnIdle(wxIdleEvent& event)
{
    if (!m_idleWork->GetValue() || !IsShownOnScreen())
        return;

    // Do a small amount of work, then let pending events be handled.
    for (int i = 0; i < 200; ++i, ++m_candidate) {
        bool prime = true;
        for (long d = 2; d * d <= m_candidate; ++d) {
            if (m_candidate % d == 0) {
                prime = false;
                break;
            }
        }
        if (prime) {
            ++m_primes;
            m_largest = m_candidate;
        }
    }
    m_primeLabel->SetLabel(wxString::Format("%ld primes below %ld, the largest is %ld", m_primes,
                                            m_candidate, m_largest));
    // Without this, the next idle event only comes after some other event.
    event.RequestMore();
}

void TimersPage::RunSimulation()
{
    wxUIActionSimulator simulator;

    m_simText->Clear();
    m_simText->SetFocus();
    wxYield();
    simulator.Text("Typed by wxUIActionSimulator");
    wxYield();

    // Click in the middle of the button.
    simulator.MouseMove(m_simButton->ClientToScreen(wxPoint(m_simButton->GetSize().x / 2,
                                                            m_simButton->GetSize().y / 2)));
    wxYield();
    simulator.MouseClick();
    wxYield();

    // Scroll the list by turning the wheel towards the user.
    simulator.MouseMove(m_simList->ClientToScreen(wxPoint(m_simList->GetSize().x / 2,
                                                          m_simList->GetSize().y / 2)));
    wxYield();
    for (int i = 0; i < 3; ++i) {
        if (!simulator.MouseWheel(-120))
            wxLogMessage("Simulating the mouse wheel is not supported here.");
        wxYield();
    }
    wxLogMessage("Simulation done");
}

WXSHOWCASE_PAGE(TimersPage, core::category::kEvents, 50, "Timers, idle time and automation",
                "Periodic and one-shot timers measured with a stop watch, background work in "
                "idle events, yielding during long tasks, and simulated user input.",
                "wxTimer", "wxTimerEvent", "wxStopWatch", "wxIdleEvent", "wxUIActionSimulator");

}  // namespace
