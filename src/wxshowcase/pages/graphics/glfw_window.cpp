#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#if defined(WXSHOWCASE_HAVE_OPENGL) && defined(WXSHOWCASE_HAVE_GLFW)

// glad first, and GLFW told not to include any GL header itself.
#include "wxshowcase/pages/graphics/gl_scene.hpp"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <wx/checkbox.h>
#include <wx/log.h>
#include <wx/slider.h>
#include <wx/timer.h>

namespace {

using namespace wxshowcase;

// A GLFW window that lives next to the wxWidgets windows of the program.
//
// GLFW has no event loop of its own: somebody has to call glfwPollEvents()
// regularly. Here a wxTimer does it, and also renders a frame each time, so
// the wxWidgets event loop drives both toolkits. The controls of the page
// (wxWidgets) change what is drawn in the GLFW window, and the input GLFW
// receives is reported in the wxWidgets log.
class GlfwPage : public ui::DemoPage {
public:
    explicit GlfwPage(wxWindow* parent);
    ~GlfwPage() override;

private:
    bool InitLibrary();
    void OpenWindow();
    void CloseWindow();
    void OnTimer(wxTimerEvent& event);
    void UpdateControls();

    static GlfwPage* From(GLFWwindow* window)
    {
        return static_cast<GlfwPage*>(glfwGetWindowUserPointer(window));
    }

    wxButton* m_open = nullptr;
    wxButton* m_close = nullptr;
    wxCheckBox* m_animate = nullptr;
    wxSlider* m_speed = nullptr;
    wxStaticText* m_status = nullptr;
    wxTimer m_timer;

    GLFWwindow* m_window = nullptr;
    pages::GlScene m_scene;
    bool m_libraryReady = false;
    float m_angleX = 0.5f;
    float m_angleY = 0.0f;
    double m_lastX = 0, m_lastY = 0;
    bool m_dragging = false;
};

GlfwPage::GlfwPage(wxWindow* parent) : DemoPage(parent), m_timer(this)
{
    AddNote("wxGLCanvas is the wxWidgets way to use OpenGL. This page shows that a GLFW window "
            "can also live in a wxWidgets program, sharing the rendering code.");

    auto* window = AddSection("GLFW window", wxHORIZONTAL);
    m_open = ui::ActionButton(Box(window), "Open the GLFW window", [this] { OpenWindow(); });
    m_close = ui::ActionButton(Box(window), "Close it", [this] { CloseWindow(); });
    window->Add(m_open, ui::Cell());
    window->Add(m_close, ui::Cell());

    auto* controls = AddSection("wxWidgets controls acting on the GLFW window", wxHORIZONTAL);
    m_animate = new wxCheckBox(Box(controls), wxID_ANY, "Rotate");
    m_animate->SetValue(true);
    m_speed = new wxSlider(Box(controls), wxID_ANY, 30, 0, 100, wxDefaultPosition,
                           FromDIP(wxSize(220, -1)));
    controls->Add(m_animate, ui::Cell());
    controls->Add(ui::Label(Box(controls), "Speed:"), ui::Cell());
    controls->Add(m_speed, ui::Cell());

    auto* status = AddSection("Status");
    m_status = ui::Label(Box(status), "GLFW is initialised when the window is first opened.");
    status->Add(m_status, ui::Fill());
    status->Add(ui::Note(Box(status),
                         "In the GLFW window: drag to rotate, press keys to see them logged "
                         "here, Escape closes it."),
                wxSizerFlags().Border(wxLEFT | wxRIGHT | wxBOTTOM));

    Bind(wxEVT_TIMER, &GlfwPage::OnTimer, this);
    UpdateControls();
}

GlfwPage::~GlfwPage()
{
    CloseWindow();
    if (m_libraryReady)
        glfwTerminate();
}

bool GlfwPage::InitLibrary()
{
    if (m_libraryReady)
        return true;

    // GLFW reports problems through a callback rather than return values.
    glfwSetErrorCallback([](int code, const char* description) {
        wxLogWarning("GLFW error 0x%08X: %s", code, wxString::FromUTF8(description));
    });
    if (!glfwInit()) {
        m_status->SetLabel("glfwInit() failed, see the log.");
        return false;
    }
    m_libraryReady = true;

    const char* platform = "an unknown platform";
    switch (glfwGetPlatform()) {
        case GLFW_PLATFORM_WIN32: platform = "Win32"; break;
        case GLFW_PLATFORM_COCOA: platform = "Cocoa"; break;
        case GLFW_PLATFORM_WAYLAND: platform = "Wayland"; break;
        case GLFW_PLATFORM_X11: platform = "X11"; break;
        default: break;
    }
    wxLogMessage("GLFW %s initialised on %s", wxString::FromUTF8(glfwGetVersionString()),
                 platform);
    return true;
}

void GlfwPage::OpenWindow()
{
    if (m_window || !InitLibrary())
        return;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);  // required on macOS
    glfwWindowHint(GLFW_SAMPLES, 4);
    m_window = glfwCreateWindow(FromDIP(480), FromDIP(360), "GLFW window in a wxWidgets program",
                                nullptr, nullptr);
    if (!m_window) {
        m_status->SetLabel("The GLFW window could not be created, see the log.");
        return;
    }

    glfwMakeContextCurrent(m_window);
    glfwSwapInterval(0);  // the timer paces the frames, don't block in swap
    // Here glad gets the GL functions from GLFW; compare with the wxGLCanvas
    // page, where it has to find them itself.
    const bool ok = m_scene.Init(glfwGetProcAddress);
    const wxString description = wxString::FromUTF8(m_scene.Describe());
    glfwMakeContextCurrent(nullptr);
    if (!ok) {
        wxLogError("GLFW window: %s", wxString::FromUTF8(m_scene.GetError()));
        CloseWindow();
        return;
    }

    // GLFW callbacks are plain functions: the user pointer leads back to
    // this object. They run inside glfwPollEvents(), i.e. in OnTimer().
    glfwSetWindowUserPointer(m_window, this);
    glfwSetKeyCallback(m_window, [](GLFWwindow* window, int key, int, int action, int) {
        if (action != GLFW_PRESS)
            return;
        if (key == GLFW_KEY_ESCAPE) {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
            return;
        }
        const char* name = glfwGetKeyName(key, 0);
        wxLogMessage("GLFW key callback: key %d%s%s", key, name ? ", " : "",
                     name ? wxString::FromUTF8(name) : wxString());
    });
    glfwSetMouseButtonCallback(m_window, [](GLFWwindow* window, int button, int action, int) {
        if (button != GLFW_MOUSE_BUTTON_LEFT)
            return;
        GlfwPage* self = From(window);
        self->m_dragging = action == GLFW_PRESS;
        glfwGetCursorPos(window, &self->m_lastX, &self->m_lastY);
    });
    glfwSetCursorPosCallback(m_window, [](GLFWwindow* window, double x, double y) {
        GlfwPage* self = From(window);
        if (self->m_dragging) {
            self->m_angleY += static_cast<float>(x - self->m_lastX) * 0.01f;
            self->m_angleX += static_cast<float>(y - self->m_lastY) * 0.01f;
        }
        self->m_lastX = x;
        self->m_lastY = y;
    });

    m_status->SetLabel(description);
    wxLogMessage("GLFW window opened: %s", description);
    m_timer.Start(16);
    UpdateControls();
}

void GlfwPage::CloseWindow()
{
    m_timer.Stop();
    if (!m_window)
        return;
    glfwMakeContextCurrent(m_window);
    m_scene.Destroy();
    glfwMakeContextCurrent(nullptr);
    glfwDestroyWindow(m_window);
    m_window = nullptr;
    m_dragging = false;
    wxLogMessage("GLFW window closed");
    UpdateControls();
}

void GlfwPage::OnTimer(wxTimerEvent&)
{
    if (!m_window)
        return;

    glfwPollEvents();  // runs the callbacks set above
    if (glfwWindowShouldClose(m_window)) {
        CloseWindow();
        return;
    }

    if (m_animate->GetValue() && !m_dragging)
        m_angleY += static_cast<float>(m_speed->GetValue()) * 0.001f;

    int width = 0, height = 0;
    glfwGetFramebufferSize(m_window, &width, &height);
    glfwMakeContextCurrent(m_window);
    m_scene.Render(width, height, m_angleX, m_angleY);
    glfwSwapBuffers(m_window);
    // Release the context so that wxGLCanvas can make its own current.
    glfwMakeContextCurrent(nullptr);
}

void GlfwPage::UpdateControls()
{
    m_open->Enable(m_window == nullptr);
    m_close->Enable(m_window != nullptr);
}

}  // namespace

#else  // no OpenGL or no GLFW

namespace {

using namespace wxshowcase;

class GlfwPage : public ui::UnavailablePage {
public:
    explicit GlfwPage(wxWindow* parent)
        : UnavailablePage(parent, "The GLFW window",
                          "Configure with -DWXSHOWCASE_USE_GLFW=ON (it is off by default on "
                          "macOS, where GLFW and wxWidgets both want to own the application).")
    {
    }
};

}  // namespace

#endif

namespace {

WXSHOWCASE_PAGE(GlfwPage, wxshowcase::core::category::kGraphics, 90, "OpenGL (GLFW window)",
                "A GLFW window opened from a wxWidgets program and driven by its event loop, "
                "rendering the same glad2-based scene as the wxGLCanvas page.",
                "wxTimer", "wxSlider", "wxCheckBox");

}  // namespace
