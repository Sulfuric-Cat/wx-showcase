#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/dcclient.h>
#include <wx/frame.h>
#include <wx/graphics.h>
#include <wx/log.h>
#include <wx/minifram.h>
#include <wx/slider.h>
#include <wx/timer.h>
#include <wx/toplevel.h>

namespace {

using namespace wxshowcase;

// Runs a function once, after a delay, then deletes itself.
class OneShot : public wxTimer {
public:
    static void After(int milliseconds, std::function<void()> action)
    {
        (new OneShot(std::move(action)))->StartOnce(milliseconds);
    }

    void Notify() override
    {
        m_action();
        delete this;
    }

private:
    explicit OneShot(std::function<void()> action) : m_action(std::move(action)) {}

    std::function<void()> m_action;
};

// A frame that is not a rectangle: its shape is a wxGraphicsPath, and it is
// moved by dragging anywhere inside it.
class ShapedFrame : public wxFrame {
public:
    explicit ShapedFrame(wxWindow* parent)
        : wxFrame(parent, wxID_ANY, "Shaped frame", wxDefaultPosition, wxDefaultSize,
                  wxFRAME_SHAPED | wxFRAME_NO_TASKBAR | wxFRAME_FLOAT_ON_PARENT | wxBORDER_NONE)
    {
        const int size = FromDIP(220);
        SetSize(size, size);
        SetBackgroundColour(wxColour(41, 128, 185));

        // A circle with a bite taken out.
        wxGraphicsPath path = wxGraphicsRenderer::GetDefaultRenderer()->CreatePath();
        path.AddCircle(size / 2.0, size / 2.0, size / 2.0 - 1);
        path.AddCircle(size * 0.82, size * 0.2, size * 0.16);
        SetShape(path);

        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            wxPaintDC dc(this);
            dc.SetTextForeground(*wxWHITE);
            dc.SetFont(GetFont().Bold());
            dc.DrawLabel("Drag me\n\nDouble-click to close", GetClientRect(), wxALIGN_CENTRE);
        });
        Bind(wxEVT_LEFT_DOWN, [this](wxMouseEvent& event) {
            CaptureMouse();
            m_grab = event.GetPosition();
        });
        Bind(wxEVT_LEFT_UP, [this](wxMouseEvent&) {
            if (HasCapture())
                ReleaseMouse();
        });
        Bind(wxEVT_MOTION, [this](wxMouseEvent& event) {
            if (event.Dragging() && HasCapture())
                Move(ClientToScreen(event.GetPosition()) - m_grab);
        });
        Bind(wxEVT_MOUSE_CAPTURE_LOST, [](wxMouseCaptureLostEvent&) {});
        Bind(wxEVT_LEFT_DCLICK, [this](wxMouseEvent&) { Close(); });
    }

private:
    wxPoint m_grab;
};

class TopLevelPage : public ui::DemoPage {
public:
    explicit TopLevelPage(wxWindow* parent);

private:
    void NewFrame(const wxString& title, long style, const wxString& text);
    wxTopLevelWindow* Main() const
    {
        return wxDynamicCast(wxGetTopLevelParent(const_cast<TopLevelPage*>(this)),
                             wxTopLevelWindow);
    }
};

TopLevelPage::TopLevelPage(wxWindow* parent) : DemoPage(parent)
{
    const auto add = [](wxStaticBoxSizer* section, const wxString& label,
                            std::function<void()> action) {
        section->Add(ui::ActionButton(Box(section), label, std::move(action)), ui::Cell());
    };

    // --- Frame styles ------------------------------------------------------
    auto* styles = AddSection("Frames with different styles", wxHORIZONTAL);
    add(styles, "Default", [this] {
        NewFrame("wxDEFAULT_FRAME_STYLE", wxDEFAULT_FRAME_STYLE,
                 "Caption, system menu, minimise, maximise and close buttons, resizable.");
    });
    add(styles, "Fixed size", [this] {
        NewFrame("Not resizable",
                 wxDEFAULT_FRAME_STYLE & ~(wxRESIZE_BORDER | wxMAXIMIZE_BOX),
                 "Without wxRESIZE_BORDER and wxMAXIMIZE_BOX.");
    });
    add(styles, "Tool window", [this] {
        NewFrame("wxFRAME_TOOL_WINDOW",
                 wxCAPTION | wxCLOSE_BOX | wxRESIZE_BORDER | wxFRAME_TOOL_WINDOW |
                     wxFRAME_FLOAT_ON_PARENT,
                 "A small caption, no taskbar entry, always above its parent.");
    });
    add(styles, "Always on top", [this] {
        NewFrame("wxSTAY_ON_TOP", wxDEFAULT_FRAME_STYLE | wxSTAY_ON_TOP,
                 "Stays above all the other windows.");
    });
    add(styles, "wxMiniFrame", [this] {
        auto* frame = new wxMiniFrame(Main(), wxID_ANY, "wxMiniFrame", wxDefaultPosition,
                                      FromDIP(wxSize(240, 120)),
                                      wxCAPTION | wxCLOSE_BOX | wxRESIZE_BORDER);
        new wxStaticText(frame, wxID_ANY, "  A palette-like frame.");
        frame->CentreOnParent();
        frame->Show();
    });
    add(styles, "Shaped", [this] {
        auto* frame = new ShapedFrame(Main());
        frame->CentreOnParent();
        frame->Show();
    });

    // --- Operations on the main window -------------------------------------
    auto* state = AddSection("Operations on the main window of this program", wxHORIZONTAL);
    add(state, "Maximise / restore", [this] { Main()->Maximize(!Main()->IsMaximized()); });
    add(state, "Minimise for 2 seconds", [this] {
        Main()->Iconize();
        OneShot::After(2000, [this] {
            Main()->Iconize(false);
            Main()->Raise();
        });
    });
    add(state, "Full screen for 3 seconds", [this] {
        Main()->ShowFullScreen(true, wxFULLSCREEN_NOBORDER | wxFULLSCREEN_NOCAPTION);
        OneShot::After(3000, [this] { Main()->ShowFullScreen(false); });
    });
    add(state, "Request attention", [this] {
        // Flashes the taskbar button or bounces the dock icon; only visible
        // when the window is not the active one.
        Main()->RequestUserAttention(wxUSER_ATTENTION_INFO);
        wxLogMessage("RequestUserAttention(): switch to another program within a second or two "
                     "to see it");
    });
    add(state, "Centre on the screen", [this] { Main()->Centre(wxBOTH); });
    add(state, "Disable the close button for 3 s", [this] {
        if (!Main()->EnableCloseButton(false)) {
            wxLogMessage("The close button cannot be disabled on this platform.");
            return;
        }
        OneShot::After(3000, [this] { Main()->EnableCloseButton(true); });
    });

    // --- Transparency ------------------------------------------------------
    auto* opacity = AddSection("Transparency of the whole window", wxHORIZONTAL);
    auto* slider = new wxSlider(Box(opacity), wxID_ANY, 255, 60, 255, wxDefaultPosition,
                                FromDIP(wxSize(260, -1)), wxSL_HORIZONTAL | wxSL_VALUE_LABEL);
    slider->Enable(Main()->CanSetTransparent());
    slider->Bind(wxEVT_SLIDER, [this](wxCommandEvent& event) {
        Main()->SetTransparent(static_cast<wxByte>(event.GetInt()));
    });
    opacity->Add(ui::Label(Box(opacity), "SetTransparent():"), ui::Cell());
    opacity->Add(slider, ui::Cell());
    if (!Main()->CanSetTransparent())
        opacity->Add(ui::Note(Box(opacity), "needs a compositing window manager"), ui::Cell());

    // --- Information -------------------------------------------------------
    auto* info = AddSection("About the main window");
    auto* text = ui::Label(Box(info), wxString());
    info->Add(text, ui::Fill());
    const auto describe = [this, text] {
                  wxTopLevelWindow* main = Main();
                  const wxRect rect = main->GetScreenRect();
                  text->SetLabel(wxString::Format(
                      "Title: \"%s\"\nPosition (%d, %d), size %d x %d, client size %d x %d\n"
                      "Maximised: %s, full screen: %s, active: %s, content scale factor: %.2f",
                      main->GetTitle(), rect.x, rect.y, rect.width, rect.height,
                      main->GetClientSize().x, main->GetClientSize().y,
                      main->IsMaximized() ? "yes" : "no", main->IsFullScreen() ? "yes" : "no",
                      main->IsActive() ? "yes" : "no", main->GetContentScaleFactor()));
                  FitInside();
    };
    info->Add(ui::ActionButton(Box(info), "Refresh", describe),
              wxSizerFlags().Border(wxLEFT | wxRIGHT | wxBOTTOM));
    // Once the page has been laid out and shown.
    CallAfter(describe);
}

void TopLevelPage::NewFrame(const wxString& title, long style, const wxString& text)
{
    auto* frame = new wxFrame(Main(), wxID_ANY, title, wxDefaultPosition,
                              FromDIP(wxSize(380, 160)), style);
    auto* panel = new wxPanel(frame);
    auto* sizer = new wxBoxSizer(wxVERTICAL);
    sizer->Add(new wxStaticText(panel, wxID_ANY, text), wxSizerFlags().DoubleBorder());
    panel->SetSizer(sizer);
    frame->Bind(wxEVT_CLOSE_WINDOW, [title](wxCloseEvent& event) {
        wxLogMessage("wxEVT_CLOSE_WINDOW for \"%s\"", title);
        event.Skip();  // the default handler destroys the frame
    });
    frame->CentreOnParent();
    frame->Show();
}

WXSHOWCASE_PAGE(TopLevelPage, core::category::kDesktop, 10, "Top-level windows",
                "Frames with various styles, a frame with a custom shape, and what can be "
                "done to a window: maximising, minimising, full screen, attention requests "
                "and transparency.",
                "wxTopLevelWindow", "wxFrame", "wxMiniFrame", "wxCloseEvent", "wxGraphicsPath");

}  // namespace
