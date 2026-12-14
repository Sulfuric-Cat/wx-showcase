#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/checkbox.h>
#include <wx/eventfilter.h>
#include <wx/log.h>
#include <wx/tglbtn.h>

namespace {

using namespace wxshowcase;

// --- A new event type using an existing event class -------------------------
wxDEFINE_EVENT(EVT_SHOWCASE_PING, wxCommandEvent);

// --- A new event class carrying its own data --------------------------------
class MeasurementEvent;
wxDEFINE_EVENT(EVT_SHOWCASE_MEASUREMENT, MeasurementEvent);

class MeasurementEvent : public wxEvent {
public:
    MeasurementEvent(int id, double value, const wxString& unit)
        : wxEvent(id, EVT_SHOWCASE_MEASUREMENT), m_value(value), m_unit(unit)
    {
        // Behave like a command event: go up the window hierarchy.
        m_propagationLevel = wxEVENT_PROPAGATE_MAX;
    }

    double GetValue() const { return m_value; }
    const wxString& GetUnit() const { return m_unit; }

    // Events queued for later processing are copied with Clone().
    wxEvent* Clone() const override { return new MeasurementEvent(*this); }

private:
    double m_value;
    wxString m_unit;
};

void FreeFunctionHandler(wxCommandEvent&)
{
    wxLogMessage("    handled by a free function");
}

struct Functor {
    void operator()(wxCommandEvent&) const { wxLogMessage("    handled by a function object"); }
};

// Sees every event of the application before any window does.
class CountingFilter : public wxEventFilter {
public:
    int FilterEvent(wxEvent& event) override
    {
        const wxEventType type = event.GetEventType();
        if (type == wxEVT_LEFT_DOWN || type == wxEVT_RIGHT_DOWN)
            ++clicks;
        else if (type == wxEVT_KEY_DOWN)
            ++keys;
        return Event_Skip;  // let normal processing continue
    }

    int clicks = 0;
    int keys = 0;
};

class EventHandlingPage : public ui::DemoPage {
public:
    explicit EventHandlingPage(wxWindow* parent);
    ~EventHandlingPage() override
    {
        if (m_filterInstalled)
            wxEvtHandler::RemoveFilter(&m_filter);
    }

private:
    void OnMemberHandler(wxCommandEvent& event);
    wxPanel* NewLevel(wxWindow* parent, const wxString& name, const wxColour& colour,
                      wxCheckBox** skip);

    CountingFilter m_filter;
    bool m_filterInstalled = false;
    wxCheckBox* m_skip[3] = {};
};

EventHandlingPage::EventHandlingPage(wxWindow* parent) : DemoPage(parent)
{
    // --- Bind ---------------------------------------------------------------
    auto* binding = AddSection("Bind() accepts any callable and can be undone", wxHORIZONTAL);
    auto* target = new wxButton(Box(binding), wxID_ANY, "Click me");
    target->Bind(wxEVT_BUTTON, [](wxCommandEvent& event) {
        wxLogMessage("wxEVT_BUTTON:");
        wxLogMessage("    handled by a lambda (bound last, called first)");
        event.Skip();  // without this the handlers bound earlier are not called
    });
    binding->Add(target, ui::Cell());

    const auto addToggle = [&](const wxString& label, std::function<void(bool)> rebind) {
        auto* toggle = new wxCheckBox(Box(binding), wxID_ANY, label);
        toggle->Bind(wxEVT_CHECKBOX, [rebind](wxCommandEvent& event) { rebind(event.IsChecked()); });
        binding->Add(toggle, ui::Cell());
    };
    addToggle("Member function", [this, target](bool on) {
        if (on)
            target->Bind(wxEVT_BUTTON, &EventHandlingPage::OnMemberHandler, this);
        else
            target->Unbind(wxEVT_BUTTON, &EventHandlingPage::OnMemberHandler, this);
    });
    addToggle("Free function", [target](bool on) {
        if (on)
            target->Bind(wxEVT_BUTTON, &FreeFunctionHandler);
        else
            target->Unbind(wxEVT_BUTTON, &FreeFunctionHandler);
    });
    addToggle("Function object", [target](bool on) {
        // The same object must be given to Unbind(), hence the static.
        static Functor functor;
        if (on)
            target->Bind(wxEVT_BUTTON, functor);
        else
            target->Unbind(wxEVT_BUTTON, functor);
    });

    // --- Propagation --------------------------------------------------------
    auto* propagation = AddSection("Command events propagate to the parents until one does not "
                                   "call Skip()");
    wxPanel* outer = NewLevel(Box(propagation), "Outer panel", wxColour(214, 234, 248), &m_skip[2]);
    wxPanel* middle = NewLevel(outer, "Middle panel", wxColour(174, 214, 241), &m_skip[1]);
    wxPanel* inner = NewLevel(middle, "Inner panel", wxColour(133, 193, 233), &m_skip[0]);
    outer->GetSizer()->Add(middle, wxSizerFlags().Expand().Border());
    middle->GetSizer()->Add(inner, wxSizerFlags().Expand().Border());
    inner->GetSizer()->Add(new wxButton(inner, wxID_ANY, "Send a wxEVT_BUTTON from here"),
                           wxSizerFlags().Border());
    propagation->Add(outer, ui::Fill());

    wxPanel* const levels[] = {inner, middle, outer};
    const char* const names[] = {"inner", "middle", "outer"};
    for (int i = 0; i < 3; ++i) {
        levels[i]->Bind(wxEVT_BUTTON, [this, i, names](wxCommandEvent& event) {
            const bool skip = m_skip[i]->GetValue();
            wxLogMessage("%s panel got the event and %s", names[i],
                         skip ? "calls Skip(): it continues upwards"
                              : "does not skip: it stops here");
            event.Skip(skip);
        });
        // Mouse events, like most non-command events, are not propagated.
        levels[i]->Bind(wxEVT_LEFT_DOWN, [i, names](wxMouseEvent&) {
            wxLogMessage("wxEVT_LEFT_DOWN in the %s panel only: mouse events don't propagate",
                         names[i]);
        });
    }
    // The page is the last stop; it must not see the events of other sections.
    outer->Bind(wxEVT_BUTTON, [](wxCommandEvent& event) {
        if (event.GetSkipped())
            wxLogMessage("the page would be next");
        event.Skip(false);
    });

    // --- Custom events ------------------------------------------------------
    auto* custom = AddSection("Custom events, and three ways of sending them", wxHORIZONTAL);
    custom->Add(ui::ActionButton(Box(custom), "ProcessEvent(): now", [this] {
                    wxCommandEvent ping(EVT_SHOWCASE_PING, GetId());
                    ping.SetString("processed synchronously");
                    wxLogMessage("before ProcessEvent()");
                    ProcessWindowEvent(ping);
                    wxLogMessage("after ProcessEvent()");
                }),
                ui::Cell());
    custom->Add(ui::ActionButton(Box(custom), "QueueEvent(): later", [this] {
                    auto* ping = new wxCommandEvent(EVT_SHOWCASE_PING, GetId());
                    ping->SetString("queued, handled on the next event loop iteration");
                    wxLogMessage("before QueueEvent()");
                    QueueEvent(ping);  // takes ownership; safe from any thread
                    wxLogMessage("after QueueEvent()");
                }),
                ui::Cell());
    custom->Add(ui::ActionButton(Box(custom), "Event class with data", [this] {
                    wxQueueEvent(this, new MeasurementEvent(GetId(), 21.5, "degrees"));
                }),
                ui::Cell());
    custom->Add(ui::ActionButton(Box(custom), "CallAfter()", [this] {
                    wxLogMessage("before CallAfter()");
                    // Runs the callable once the current handler has returned.
                    CallAfter([] { wxLogMessage("the function given to CallAfter() runs"); });
                    wxLogMessage("after CallAfter()");
                }),
                ui::Cell());
    Bind(EVT_SHOWCASE_PING, [](wxCommandEvent& event) {
        wxLogMessage("EVT_SHOWCASE_PING: %s", event.GetString());
    });
    Bind(EVT_SHOWCASE_MEASUREMENT, [](MeasurementEvent& event) {
        wxLogMessage("EVT_SHOWCASE_MEASUREMENT: %.1f %s", event.GetValue(), event.GetUnit());
    });

    // --- Update UI and filters ----------------------------------------------
    auto* state = AddSection("wxUpdateUIEvent and wxEventFilter", wxHORIZONTAL);
    auto* text = new wxTextCtrl(Box(state), wxID_ANY);
    text->SetHint("Type something");
    auto* send = new wxButton(Box(state), wxID_ANY, "Enabled only when there is text");
    // Instead of enabling the button from every place that could change the
    // text, it asks, in idle time, whether it should be enabled.
    send->Bind(wxEVT_UPDATE_UI,
               [text](wxUpdateUIEvent& event) { event.Enable(!text->IsEmpty()); });
    send->Bind(wxEVT_BUTTON, [text](wxCommandEvent&) {
        wxLogMessage("Text: \"%s\"", text->GetValue());
    });
    auto* filter = new wxToggleButton(Box(state), wxID_ANY, "Count clicks and keys everywhere");
    auto* counts = ui::Label(Box(state), wxString());
    filter->Bind(wxEVT_TOGGLEBUTTON, [this](wxCommandEvent& event) {
        m_filterInstalled = event.IsChecked();
        if (m_filterInstalled)
            wxEvtHandler::AddFilter(&m_filter);
        else
            wxEvtHandler::RemoveFilter(&m_filter);
    });
    counts->Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& event) {
        event.SetText(m_filterInstalled ? wxString::Format("%d clicks, %d key presses",
                                                           m_filter.clicks, m_filter.keys)
                                        : wxString("filter not installed"));
    });
    state->Add(text, ui::Cell());
    state->Add(send, ui::Cell());
    state->Add(filter, ui::Cell());
    state->Add(counts, ui::Cell());
}

void EventHandlingPage::OnMemberHandler(wxCommandEvent& event)
{
    wxLogMessage("    handled by a member function");
    event.Skip();
}

wxPanel* EventHandlingPage::NewLevel(wxWindow* parent, const wxString& name,
                                     const wxColour& colour, wxCheckBox** skip)
{
    auto* panel = new wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_SIMPLE);
    panel->SetBackgroundColour(colour);
    panel->SetForegroundColour(wxColour(20, 40, 60));
    auto* sizer = new wxBoxSizer(wxVERTICAL);
    *skip = new wxCheckBox(panel, wxID_ANY, name + ": call Skip() in the handler");
    (*skip)->SetValue(true);
    sizer->Add(*skip, wxSizerFlags().Border());
    panel->SetSizer(sizer);
    return panel;
}

WXSHOWCASE_PAGE(EventHandlingPage, core::category::kEvents, 10, "Event handling",
                "How events reach their handlers: Bind() and Unbind() with any callable, "
                "propagation and Skip(), custom event types and classes, synchronous and "
                "queued delivery, CallAfter(), UI update events and application-wide filters.",
                "wxEvtHandler", "wxEvent", "wxCommandEvent", "wxUpdateUIEvent", "wxEventFilter");

}  // namespace
