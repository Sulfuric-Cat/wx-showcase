#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/activityindicator.h>
#include <wx/appprogress.h>
#include <wx/button.h>
#include <wx/gauge.h>
#include <wx/log.h>
#include <wx/scrolbar.h>
#include <wx/slider.h>
#include <wx/spinbutt.h>
#include <wx/spinctrl.h>
#include <wx/tglbtn.h>
#include <wx/timer.h>

#include <memory>

namespace {

using namespace wxshowcase;

class RangesPage : public ui::DemoPage {
public:
    explicit RangesPage(wxWindow* parent);

private:
    void SetLevel(int percent);

    wxSlider* m_slider = nullptr;
    wxGauge* m_gauge = nullptr;
    wxGauge* m_vertical = nullptr;
    wxGauge* m_pulse = nullptr;
    wxScrollBar* m_scrollBar = nullptr;
    wxSpinCtrl* m_spin = nullptr;
    wxTimer m_timer;
    // Progress shown on the application's taskbar button / dock icon.
    std::unique_ptr<wxAppProgressIndicator> m_appProgress;
};

RangesPage::RangesPage(wxWindow* parent) : DemoPage(parent), m_timer(this)
{
    AddNote("The slider, spin control, scroll bar and gauges of the first two sections are "
            "linked: change one and the others follow.");

    // --- Slider and gauges -------------------------------------------------
    auto* sliders = AddSection("wxSlider and wxGauge", wxHORIZONTAL);
    auto* column = new wxBoxSizer(wxVERTICAL);
    m_slider = new wxSlider(Box(sliders), wxID_ANY, 40, 0, 100, wxDefaultPosition, wxDefaultSize,
                            wxSL_HORIZONTAL | wxSL_LABELS | wxSL_AUTOTICKS);
    m_slider->SetTickFreq(10);
    m_gauge = new wxGauge(Box(sliders), wxID_ANY, 100, wxDefaultPosition, wxDefaultSize,
                          wxGA_HORIZONTAL | wxGA_SMOOTH);
    m_pulse = new wxGauge(Box(sliders), wxID_ANY, 100);
    column->Add(m_slider, wxSizerFlags().Expand());
    column->Add(m_gauge, wxSizerFlags().Expand().Border(wxTOP));
    column->Add(ui::Note(Box(sliders), "Indeterminate mode, wxGauge::Pulse():"),
                wxSizerFlags().Border(wxTOP));
    column->Add(m_pulse, wxSizerFlags().Expand().Border(wxTOP, FromDIP(4)));
    sliders->Add(column, ui::Fill(1));

    auto* verticalSlider = new wxSlider(Box(sliders), wxID_ANY, 40, 0, 100, wxDefaultPosition,
                                        FromDIP(wxSize(-1, 130)),
                                        wxSL_VERTICAL | wxSL_INVERSE | wxSL_VALUE_LABEL);
    m_vertical = new wxGauge(Box(sliders), wxID_ANY, 100, wxDefaultPosition,
                             FromDIP(wxSize(-1, 130)), wxGA_VERTICAL);
    sliders->Add(verticalSlider, ui::Fill());
    sliders->Add(m_vertical, ui::Fill());

    // --- Spin controls and scroll bar -------------------------------------
    auto* spins = AddSection("Spin controls and wxScrollBar");
    auto* grid = new wxFlexGridSizer(4, FromDIP(wxSize(8, 6)));
    grid->AddGrowableCol(3, 1);
    spins->Add(grid, ui::Fill());

    m_spin = new wxSpinCtrl(Box(spins), wxID_ANY, wxString(), wxDefaultPosition, wxDefaultSize,
                            wxSP_ARROW_KEYS | wxSP_WRAP, 0, 100, 40);
    grid->Add(ui::Label(Box(spins), "wxSpinCtrl (wraps):"), wxSizerFlags().CentreVertical());
    grid->Add(m_spin);

    auto* spinDouble = new wxSpinCtrlDouble(Box(spins), wxID_ANY, wxString(), wxDefaultPosition,
                                            wxDefaultSize, wxSP_ARROW_KEYS, -1.0, 1.0, 0.25, 0.05);
    spinDouble->SetDigits(2);
    grid->Add(ui::Label(Box(spins), "wxSpinCtrlDouble:"), wxSizerFlags().CentreVertical());
    grid->Add(spinDouble);

    auto* hex = new wxSpinCtrl(Box(spins), wxID_ANY, wxString(), wxDefaultPosition, wxDefaultSize,
                               wxSP_ARROW_KEYS, 0, 255, 171);
    hex->SetBase(16);
    grid->Add(ui::Label(Box(spins), "Hexadecimal (SetBase):"), wxSizerFlags().CentreVertical());
    grid->Add(hex);

    // wxSpinButton has no text part: the program shows the value itself.
    auto* buttonRow = new wxBoxSizer(wxHORIZONTAL);
    auto* spinValue = ui::Label(Box(spins), "Step 3 of 10");
    auto* spinButton = new wxSpinButton(Box(spins), wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                        wxSP_HORIZONTAL);
    spinButton->SetRange(1, 10);
    spinButton->SetValue(3);
    spinButton->Bind(wxEVT_SPIN, [spinValue](wxSpinEvent& event) {
        spinValue->SetLabel(wxString::Format("Step %d of 10", event.GetPosition()));
    });
    buttonRow->Add(spinButton, wxSizerFlags().CentreVertical());
    buttonRow->Add(spinValue, wxSizerFlags().CentreVertical().Border(wxLEFT));
    grid->Add(ui::Label(Box(spins), "wxSpinButton:"), wxSizerFlags().CentreVertical());
    grid->Add(buttonRow, wxSizerFlags().Expand());

    m_scrollBar = new wxScrollBar(Box(spins), wxID_ANY);
    // position, thumb size, range, page size
    m_scrollBar->SetScrollbar(40, 10, 110, 10);
    spins->Add(ui::Label(Box(spins), "wxScrollBar:"), wxSizerFlags().Border(wxLEFT | wxRIGHT));
    spins->Add(m_scrollBar, ui::Fill());

    // --- Activity ----------------------------------------------------------
    auto* activity = AddSection("wxActivityIndicator and wxAppProgressIndicator", wxHORIZONTAL);
    auto* indicator = new wxActivityIndicator(Box(activity));
    indicator->Start();
    auto* running = new wxToggleButton(Box(activity), wxID_ANY, "Running");
    running->SetValue(true);
    running->Bind(wxEVT_TOGGLEBUTTON, [indicator](wxCommandEvent& event) {
        if (event.IsChecked())
            indicator->Start();
        else
            indicator->Stop();
    });
    auto* taskbar = new wxToggleButton(Box(activity), wxID_ANY, "Show progress on the taskbar");
    taskbar->Bind(wxEVT_TOGGLEBUTTON, [this](wxCommandEvent& event) {
        if (event.IsChecked()) {
            m_appProgress =
                std::make_unique<wxAppProgressIndicator>(wxGetTopLevelParent(this), 100);
            if (!m_appProgress->IsAvailable())
                wxLogMessage("This platform has no application progress indicator.");
            m_appProgress->SetValue(m_slider->GetValue());
        } else {
            m_appProgress.reset();
        }
    });
    activity->Add(indicator, ui::Cell());
    activity->Add(running, ui::Cell());
    activity->Add(taskbar, ui::Cell());

    m_slider->Bind(wxEVT_SLIDER, [this](wxCommandEvent& event) { SetLevel(event.GetInt()); });
    verticalSlider->Bind(wxEVT_SLIDER,
                         [this](wxCommandEvent& event) { SetLevel(event.GetInt()); });
    m_spin->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent& event) { SetLevel(event.GetPosition()); });
    m_scrollBar->Bind(wxEVT_SCROLL_CHANGED, [this](wxScrollEvent& event) {
        SetLevel(event.GetPosition());
        wxLogMessage("wxEVT_SCROLL_CHANGED: position %d", event.GetPosition());
    });
    m_scrollBar->Bind(wxEVT_SCROLL_THUMBTRACK,
                      [this](wxScrollEvent& event) { SetLevel(event.GetPosition()); });
    spinDouble->Bind(wxEVT_SPINCTRLDOUBLE, [](wxSpinDoubleEvent& event) {
        wxLogMessage("wxEVT_SPINCTRLDOUBLE: %.2f", event.GetValue());
    });

    Bind(wxEVT_TIMER, [this](wxTimerEvent&) { m_pulse->Pulse(); });
    m_timer.Start(60);
    SetLevel(40);
}

void RangesPage::SetLevel(int percent)
{
    m_slider->SetValue(percent);
    m_gauge->SetValue(percent);
    m_vertical->SetValue(percent);
    m_spin->SetValue(percent);
    m_scrollBar->SetThumbPosition(percent);
    if (m_appProgress)
        m_appProgress->SetValue(percent);
}

WXSHOWCASE_PAGE(RangesPage, core::category::kControls, 40, "Sliders, gauges and spin controls",
                "Controls for numeric values and progress, including the busy indicator and "
                "progress shown on the taskbar button.",
                "wxSlider", "wxGauge", "wxSpinCtrl", "wxSpinCtrlDouble", "wxSpinButton",
                "wxScrollBar", "wxActivityIndicator", "wxAppProgressIndicator");

}  // namespace
