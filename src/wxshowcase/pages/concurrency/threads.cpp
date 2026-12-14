#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/gauge.h>
#include <wx/listbox.h>
#include <wx/log.h>
#include <wx/msgqueue.h>
#include <wx/stopwatch.h>
#include <wx/thread.h>

#include <atomic>
#include <chrono>
#include <memory>
#include <thread>
#include <vector>

namespace {

using namespace wxshowcase;

enum { ID_Progress = wxID_HIGHEST + 600, ID_Finished, ID_JobDone };

// --- A worker thread reporting to the GUI ------------------------------------
//
// Only the main thread may touch windows. A worker therefore sends events,
// which are delivered to their handler in the main thread.
class PrimeThread : public wxThread {
public:
    PrimeThread(wxEvtHandler* handler, long limit)
        : wxThread(wxTHREAD_JOINABLE), m_handler(handler), m_limit(limit)
    {
    }

protected:
    ExitCode Entry() override
    {
        long count = 0;
        int lastPercent = -1;
        for (long n = 2; n <= m_limit; ++n) {
            // A well-behaved thread checks regularly whether it was asked
            // to stop (by wxThread::Delete()).
            if (n % 512 == 0 && TestDestroy())
                return static_cast<ExitCode>(nullptr);

            bool prime = true;
            for (long d = 2; d * d <= n; ++d) {
                if (n % d == 0) {
                    prime = false;
                    break;
                }
            }
            count += prime;

            const int percent = static_cast<int>(n * 100 / m_limit);
            if (percent != lastPercent) {
                lastPercent = percent;
                auto* event = new wxThreadEvent(wxEVT_THREAD, ID_Progress);
                event->SetInt(percent);
                wxQueueEvent(m_handler, event);  // thread-safe, takes ownership
            }
        }
        auto* event = new wxThreadEvent(wxEVT_THREAD, ID_Finished);
        event->SetPayload(count);  // any copyable value can travel in the event
        wxQueueEvent(m_handler, event);
        return static_cast<ExitCode>(nullptr);
    }

private:
    wxEvtHandler* m_handler;
    long m_limit;
};

// --- A pool of threads fed through a message queue ----------------------------

struct JobResult {
    int job = 0;
    int worker = 0;
    long milliseconds = 0;
};

class PoolThread : public wxThread {
public:
    PoolThread(wxEvtHandler* handler, wxMessageQueue<int>& jobs, int number)
        : wxThread(wxTHREAD_JOINABLE), m_handler(handler), m_jobs(jobs), m_number(number)
    {
    }

protected:
    ExitCode Entry() override
    {
        for (;;) {
            int job = 0;
            // Blocks until a job is posted to the queue.
            if (m_jobs.Receive(job) != wxMSGQUEUE_NO_ERROR || job < 0)
                break;  // a negative number tells the thread to finish
            const long duration = 150 + (job * 137) % 400;
            wxThread::Sleep(static_cast<unsigned long>(duration));  // the "work"

            auto* event = new wxThreadEvent(wxEVT_THREAD, ID_JobDone);
            event->SetPayload(JobResult{job, m_number, duration});
            wxQueueEvent(m_handler, event);
        }
        return static_cast<ExitCode>(nullptr);
    }

private:
    wxEvtHandler* m_handler;
    wxMessageQueue<int>& m_jobs;
    int m_number;
};

class ThreadsPage : public ui::DemoPage {
public:
    explicit ThreadsPage(wxWindow* parent);
    ~ThreadsPage() override;

private:
    void StopWorker();
    void CompareLocks();

    // Worker.
    std::unique_ptr<PrimeThread> m_worker;
    wxGauge* m_gauge = nullptr;
    wxStaticText* m_workerStatus = nullptr;
    wxStopWatch m_workerWatch;

    // Pool.
    wxMessageQueue<int> m_jobs;
    std::vector<std::unique_ptr<PoolThread>> m_pool;
    wxListBox* m_poolList = nullptr;
    int m_nextJob = 1;

    // Helper threads started by the other buttons.
    std::vector<std::thread> m_helpers;
    wxTextCtrl* m_lockOutput = nullptr;
};

ThreadsPage::ThreadsPage(wxWindow* parent) : DemoPage(parent)
{
    AddNote(wxString::Format("This machine has %d logical processors. The window stays "
                             "responsive while the threads below are running.",
                             wxThread::GetCPUCount()));

    // --- Worker ------------------------------------------------------------
    auto* worker = AddSection("wxThread: a cancellable computation reporting its progress",
                              wxHORIZONTAL);
    m_gauge = new wxGauge(Box(worker), wxID_ANY, 100, wxDefaultPosition, FromDIP(wxSize(220, -1)));
    m_workerStatus = ui::Label(Box(worker), "Not started");
    worker->Add(ui::ActionButton(Box(worker), "Count the primes below 10 million", [this] {
                    if (m_worker)
                        return;
                    m_worker = std::make_unique<PrimeThread>(this, 10000000L);
                    if (m_worker->Run() != wxTHREAD_NO_ERROR) {
                        wxLogError("The thread could not be started.");
                        m_worker.reset();
                        return;
                    }
                    m_workerWatch.Start();
                    m_workerStatus->SetLabel("Running...");
                }),
                ui::Cell());
    worker->Add(ui::ActionButton(Box(worker), "Cancel", [this] {
                    if (m_worker) {
                        StopWorker();
                        m_gauge->SetValue(0);
                        m_workerStatus->SetLabel("Cancelled");
                    }
                }),
                ui::Cell());
    worker->Add(m_gauge, ui::Cell());
    worker->Add(m_workerStatus, ui::Cell());

    Bind(wxEVT_THREAD, [this](wxThreadEvent& event) {
        if (m_worker)
            m_gauge->SetValue(event.GetInt());
    }, ID_Progress);
    Bind(wxEVT_THREAD, [this](wxThreadEvent& event) {
        if (!m_worker)
            return;
        m_worker->Wait();  // a joinable thread must be joined
        m_worker.reset();
        m_workerStatus->SetLabel(wxString::Format("%ld primes found in %.1f s",
                                                  event.GetPayload<long>(),
                                                  m_workerWatch.Time() / 1000.0));
        wxLogMessage("The worker thread finished");
    }, ID_Finished);

    // --- Pool --------------------------------------------------------------
    auto* pool = AddSection("wxMessageQueue: three threads taking jobs from a queue");
    auto* poolRow = new wxBoxSizer(wxHORIZONTAL);
    m_poolList = new wxListBox(Box(pool), wxID_ANY, wxDefaultPosition, FromDIP(wxSize(-1, 130)));
    poolRow->Add(ui::ActionButton(Box(pool), "Queue 9 jobs", [this] {
                     for (int i = 0; i < 9; ++i)
                         m_jobs.Post(m_nextJob++);
                     wxLogMessage("9 jobs posted to the queue");
                 }),
                 ui::Cell());
    poolRow->Add(ui::ActionButton(Box(pool), "Clear the list", [this] { m_poolList->Clear(); }),
                 ui::Cell());
    pool->Add(poolRow);
    pool->Add(m_poolList, ui::Fill());
    for (int number = 1; number <= 3; ++number) {
        m_pool.push_back(std::make_unique<PoolThread>(this, m_jobs, number));
        m_pool.back()->Run();
    }
    Bind(wxEVT_THREAD, [this](wxThreadEvent& event) {
        const JobResult result = event.GetPayload<JobResult>();
        m_poolList->Append(wxString::Format("Job %d done by worker %d in %ld ms", result.job,
                                            result.worker, result.milliseconds));
        m_poolList->SetFirstItem(static_cast<int>(m_poolList->GetCount()) - 1);
    }, ID_JobDone);

    // --- Synchronisation ---------------------------------------------------
    auto* locks = AddSection("Protecting shared data");
    m_lockOutput = ui::NewOutput(Box(locks), 6);
    auto* lockRow = new wxBoxSizer(wxHORIZONTAL);
    lockRow->Add(ui::ActionButton(Box(locks), "4 threads incrementing one counter",
                                  [this] { CompareLocks(); }),
                 ui::Cell());
    lockRow->Add(ui::ActionButton(Box(locks), "std::thread + CallAfter()", [this] {
                     // Standard threads work as well: CallAfter() runs a
                     // function in the main thread, from any thread.
                     m_helpers.emplace_back([this] {
                         std::this_thread::sleep_for(std::chrono::milliseconds(700));
                         const bool main = wxThread::IsMain();
                         CallAfter([main] {
                             wxLogMessage("Function queued by a std::thread (IsMain() there: "
                                          "%s), running in the main thread (IsMain() here: %s)",
                                          main ? "true" : "false",
                                          wxThread::IsMain() ? "true" : "false");
                         });
                     });
                 }),
                 ui::Cell());
    locks->Add(lockRow);
    locks->Add(m_lockOutput, ui::Fill());
}

ThreadsPage::~ThreadsPage()
{
    // No thread may outlive the page it reports to.
    StopWorker();
    for (size_t i = 0; i < m_pool.size(); ++i)
        m_jobs.Post(-1);
    for (auto& thread : m_pool)
        thread->Wait();
    for (std::thread& helper : m_helpers)
        helper.join();
}

void ThreadsPage::StopWorker()
{
    if (m_worker) {
        m_worker->Delete();  // asks the thread to stop and waits for it
        m_worker.reset();
    }
}

void ThreadsPage::CompareLocks()
{
    const int threads = 4;
    const int increments = 200000;
    wxString out = wxString::Format("%d threads, %d increments each, expected total: %d\n\n",
                                    threads, increments, threads * increments);

    const auto run = [&](const char* name, const std::function<void()>& increment,
                         const std::function<long()>& total) {
        const wxStopWatch watch;
        std::vector<std::thread> workers;
        for (int t = 0; t < threads; ++t) {
            workers.emplace_back([&increment] {
                for (int i = 0; i < increments; ++i)
                    increment();
            });
        }
        for (std::thread& worker : workers)
            worker.join();
        out += wxString::Format("%-34s total %7ld %s  %4ld ms\n", name, total(),
                                total() == static_cast<long>(threads) * increments
                                    ? "correct     "
                                    : "LOST UPDATES",
                                watch.Time());
    };

    // Reading and writing in two separate steps: another thread can get in
    // between, and its increment is then overwritten.
    std::atomic<long> unprotected{0};
    run("read, then write (no lock)",
        [&] {
            const long value = unprotected.load();
            unprotected.store(value + 1);
        },
        [&] { return unprotected.load(); });

    long withCriticalSection = 0;
    wxCriticalSection criticalSection;
    run("wxCriticalSectionLocker",
        [&] {
            const wxCriticalSectionLocker lock(criticalSection);
            ++withCriticalSection;
        },
        [&] { return withCriticalSection; });

    long withMutex = 0;
    wxMutex mutex;
    run("wxMutexLocker",
        [&] {
            const wxMutexLocker lock(mutex);
            ++withMutex;
        },
        [&] { return withMutex; });

    std::atomic<long> atomic{0};
    run("std::atomic (one atomic operation)", [&] { ++atomic; }, [&] { return atomic.load(); });

    m_lockOutput->ChangeValue(out);
}

WXSHOWCASE_PAGE(ThreadsPage, core::category::kConcurrency, 10, "Threads",
                "A cancellable worker thread reporting progress with events, a pool of "
                "threads fed through a message queue, locks compared, and cooperation with "
                "standard C++ threads.",
                "wxThread", "wxThreadEvent", "wxMessageQueue", "wxMutex", "wxMutexLocker",
                "wxCriticalSection", "wxCriticalSectionLocker", "wxStopWatch");

}  // namespace
