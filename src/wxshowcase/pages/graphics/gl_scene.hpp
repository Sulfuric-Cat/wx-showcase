// A small OpenGL 3.3 core profile scene: a lit, rotating cube.
//
// The class only issues GL calls, through glad, and knows nothing about the
// window system. That makes it usable both with wxGLCanvas and with a GLFW
// window, which is exactly what the two OpenGL pages do.
#pragma once

#ifdef WXSHOWCASE_HAVE_OPENGL

#include <glad/gl.h>

#include <string>

namespace wxshowcase::pages {

class GlScene {
public:
    // Loads the GL functions and creates the shaders and buffers. An OpenGL
    // 3.3+ context must be current.
    //
    // "load" returns the address of a GL function given its name, e.g.
    // glfwGetProcAddress. Pass nullptr to let glad find the functions in the
    // system OpenGL library itself, which is what is needed with wxGLCanvas
    // as wxWidgets has no equivalent function.
    bool Init(GLADloadfunc load = nullptr);

    // Draws a frame. The context used for Init() must be current.
    void Render(int width, int height, float angleX, float angleY);

    // Frees the GL objects. The context used for Init() must be current.
    void Destroy();

    bool IsOk() const { return m_program != 0; }
    const std::string& GetError() const { return m_error; }

    // "vendor / renderer / version" of the context.
    std::string Describe() const;

private:
    GLuint Compile(GLenum type, const char* source);

    // With glad's multi-context (MX) mode each context has its own table of
    // function pointers instead of sharing global ones.
    GladGLContext m_gl{};
    bool m_usedBuiltinLoader = false;
    GLuint m_program = 0;
    GLuint m_vertexArray = 0;
    GLuint m_vertexBuffer = 0;
    GLint m_mvpLocation = -1;
    GLint m_modelLocation = -1;
    std::string m_error;
};

}  // namespace wxshowcase::pages

#endif  // WXSHOWCASE_HAVE_OPENGL
