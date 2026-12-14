#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#ifdef WXSHOWCASE_HAVE_OPENGL

// glad must come before any header that includes the system's GL header.
#include "wxshowcase/pages/graphics/gl_scene.hpp"

#include <wx/checkbox.h>
#include <wx/dcclient.h>
#include <wx/glcanvas.h>
#include <wx/log.h>
#include <wx/timer.h>

#include <memory>

namespace {

using namespace wxshowcase;

// wxGLCanvas provides the window and, with wxGLContext, the OpenGL context.
// What is drawn in it is plain OpenGL, here through the glad loader.
class CubeCanvas : public wxGLCanvas {
public:
    CubeCanvas(wxWindow* parent, const wxGLAttributes& attributes)
        : wxGLCanvas(parent, attributes, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                     wxFULL_REPAINT_ON_RESIZE),
          m_timer(this)
    {
        // Ask for a core profile context, which is what modern OpenGL code
        // (and macOS) wants.
        wxGLContextAttrs contextAttributes;
        contextAttributes.PlatformDefaults().CoreProfile().OGLVersion(3, 3).EndList();
        m_context = std::make_unique<wxGLContext>(this, nullptr, &contextAttributes);
        if (!m_context->IsOK()) {
            wxLogError("An OpenGL 3.3 core profile context could not be created.");
            m_context.reset();
        }

        SetMinSize(FromDIP(wxSize(300, 240)));
        Bind(wxEVT_PAINT, &CubeCanvas::OnPaint, this);
        Bind(wxEVT_TIMER, [this](wxTimerEvent&) {
            m_angleY += 0.02f;
            Refresh(false);
        });
        Bind(wxEVT_LEFT_DOWN, [this](wxMouseEvent& event) {
            m_last = event.GetPosition();
            CaptureMouse();
        });
        Bind(wxEVT_LEFT_UP, [this](wxMouseEvent&) {
            if (HasCapture())
                ReleaseMouse();
        });
        Bind(wxEVT_MOUSE_CAPTURE_LOST, [](wxMouseCaptureLostEvent&) {});
        Bind(wxEVT_MOTION, [this](wxMouseEvent& event) {
            if (!event.Dragging() || !HasCapture())
                return;
            const wxPoint delta = event.GetPosition() - m_last;
            m_last = event.GetPosition();
            m_angleY += delta.x * 0.01f;
            m_angleX += delta.y * 0.01f;
            Refresh(false);
        });
    }

    ~CubeCanvas() override
    {
        // GL objects can only be freed while their context is current.
        if (m_context && m_scene.IsOk() && IsShownOnScreen()) {
            SetCurrent(*m_context);
            m_scene.Destroy();
            wxGLContext::ClearCurrent();
        }
    }

    void Animate(bool on)
    {
        if (on)
            m_timer.Start(16);
        else
            m_timer.Stop();
    }

    wxString GetDescription() const { return wxString::FromUTF8(m_scene.Describe()); }

    // Called once the context exists and the scene is ready (or has failed).
    std::function<void()> onInitialised;

private:
    void OnPaint(wxPaintEvent&)
    {
        const wxPaintDC dc(this);  // always needed in a paint handler
        if (!m_context || !IsShownOnScreen())
            return;

        // A context can only be made current once the window is on screen,
        // which is why the scene is set up here and not in the constructor.
        SetCurrent(*m_context);
        if (!m_initialised) {
            m_initialised = true;
            if (!m_scene.Init())
                wxLogError("OpenGL: %s", wxString::FromUTF8(m_scene.GetError()));
            if (onInitialised)
                onInitialised();
        }

        // OpenGL works in physical pixels.
        const wxSize size = GetClientSize() * GetContentScaleFactor();
        m_scene.Render(size.x, size.y, m_angleX, m_angleY);
        SwapBuffers();

        // Leave no context current: another library (GLFW on the next page)
        // may want to make its own current on this thread.
        wxGLContext::ClearCurrent();
    }

    std::unique_ptr<wxGLContext> m_context;
    pages::GlScene m_scene;
    wxTimer m_timer;
    wxPoint m_last;
    float m_angleX = 0.5f;
    float m_angleY = 0.7f;
    bool m_initialised = false;
};

class OpenGLPage : public wxPanel {
public:
    explicit OpenGLPage(wxWindow* parent);
};

OpenGLPage::OpenGLPage(wxWindow* parent) : wxPanel(parent)
{
    auto* sizer = new wxBoxSizer(wxVERTICAL);

    // Describe the frame buffer we would like, falling back to something
    // simpler when multisampling is not available.
    wxGLAttributes attributes;
    attributes.PlatformDefaults().RGBA().DoubleBuffer().Depth(24).SampleBuffers(1).Samplers(4)
        .EndList();
    bool multisampled = true;
    if (!wxGLCanvas::IsDisplaySupported(attributes)) {
        multisampled = false;
        attributes.Reset();
        attributes.PlatformDefaults().RGBA().DoubleBuffer().Depth(16).EndList();
    }
    if (!wxGLCanvas::IsDisplaySupported(attributes)) {
        sizer->Add(ui::Note(this, "This display does not support OpenGL rendering."),
                   wxSizerFlags().Border());
        SetSizer(sizer);
        return;
    }

    auto* canvas = new CubeCanvas(this, attributes);
    auto* animate = new wxCheckBox(this, wxID_ANY, "Animate");
    animate->SetValue(true);
    animate->Bind(wxEVT_CHECKBOX,
                  [canvas](wxCommandEvent& event) { canvas->Animate(event.IsChecked()); });
    auto* info = ui::Note(this, "Waiting for the OpenGL context...");
    canvas->onInitialised = [canvas, info, multisampled] {
        info->SetLabel(wxString::Format("%s%s", canvas->GetDescription(),
                                        multisampled ? ", 4x multisampling" : ""));
        wxLogMessage("OpenGL context: %s", canvas->GetDescription());
    };
    canvas->Animate(true);

    auto* bar = new wxBoxSizer(wxHORIZONTAL);
    bar->Add(animate, ui::Cell());
    bar->Add(ui::Label(this, "Drag with the left button to rotate the cube."), ui::Cell());
    sizer->Add(bar);
    sizer->Add(canvas, wxSizerFlags(1).Expand().Border(wxLEFT | wxRIGHT));
    sizer->Add(info, wxSizerFlags().Expand().Border());
    SetSizer(sizer);
}

}  // namespace

#else  // !WXSHOWCASE_HAVE_OPENGL

namespace {

using namespace wxshowcase;

class OpenGLPage : public ui::UnavailablePage {
public:
    explicit OpenGLPage(wxWindow* parent)
        : UnavailablePage(parent, "wxGLCanvas",
                          "wxWidgets was built without its OpenGL library (wxUSE_GLCANVAS).")
    {
    }
};

}  // namespace

#endif  // WXSHOWCASE_HAVE_OPENGL

namespace {

WXSHOWCASE_PAGE(OpenGLPage, wxshowcase::core::category::kGraphics, 80, "OpenGL (wxGLCanvas)",
                "A core profile OpenGL 3.3 scene with shaders in a wxGLCanvas, the GL "
                "functions being loaded by glad2.",
                "wxGLCanvas", "wxGLContext", "wxGLAttributes", "wxGLContextAttrs");

}  // namespace
