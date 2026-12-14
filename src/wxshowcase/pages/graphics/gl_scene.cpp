#include "wxshowcase/pages/graphics/gl_scene.hpp"

#ifdef WXSHOWCASE_HAVE_OPENGL

#include <array>
#include <cmath>

namespace wxshowcase::pages {

namespace {

const char kVertexShader[] = R"(#version 330 core
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec3 colour;
uniform mat4 mvp;
uniform mat4 model;
out vec3 fragNormal;
out vec3 fragColour;
void main()
{
    gl_Position = mvp * vec4(position, 1.0);
    fragNormal = mat3(model) * normal;
    fragColour = colour;
}
)";

const char kFragmentShader[] = R"(#version 330 core
in vec3 fragNormal;
in vec3 fragColour;
out vec4 result;
void main()
{
    vec3 light = normalize(vec3(0.4, 0.7, 1.0));
    float diffuse = max(dot(normalize(fragNormal), light), 0.0);
    result = vec4(fragColour * (0.25 + 0.75 * diffuse), 1.0);
}
)";

// Column-major 4x4 matrices, as OpenGL expects them.
using Matrix = std::array<float, 16>;

Matrix Multiply(const Matrix& a, const Matrix& b)
{
    Matrix result{};
    for (int column = 0; column < 4; ++column) {
        for (int row = 0; row < 4; ++row) {
            float sum = 0;
            for (int k = 0; k < 4; ++k)
                sum += a[k * 4 + row] * b[column * 4 + k];
            result[column * 4 + row] = sum;
        }
    }
    return result;
}

Matrix RotationX(float angle)
{
    const float c = std::cos(angle), s = std::sin(angle);
    return {1, 0, 0, 0, 0, c, s, 0, 0, -s, c, 0, 0, 0, 0, 1};
}

Matrix RotationY(float angle)
{
    const float c = std::cos(angle), s = std::sin(angle);
    return {c, 0, -s, 0, 0, 1, 0, 0, s, 0, c, 0, 0, 0, 0, 1};
}

Matrix Translation(float x, float y, float z)
{
    return {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, x, y, z, 1};
}

Matrix Perspective(float fovY, float aspect, float zNear, float zFar)
{
    const float f = 1.0f / std::tan(fovY / 2);
    return {f / aspect, 0, 0, 0, 0, f, 0, 0, 0, 0, (zFar + zNear) / (zNear - zFar), -1,
            0, 0, 2 * zFar * zNear / (zNear - zFar), 0};
}

// 6 faces x 2 triangles x 3 vertices, each: position, normal, colour.
std::array<float, 6 * 6 * 9> CubeVertices()
{
    struct Face {
        float normal[3];
        float u[3];
        float v[3];
        float colour[3];
    };
    const Face faces[6] = {
        {{0, 0, 1}, {1, 0, 0}, {0, 1, 0}, {0.91f, 0.30f, 0.24f}},
        {{0, 0, -1}, {-1, 0, 0}, {0, 1, 0}, {0.90f, 0.49f, 0.13f}},
        {{1, 0, 0}, {0, 0, -1}, {0, 1, 0}, {0.95f, 0.77f, 0.06f}},
        {{-1, 0, 0}, {0, 0, 1}, {0, 1, 0}, {0.18f, 0.80f, 0.44f}},
        {{0, 1, 0}, {1, 0, 0}, {0, 0, -1}, {0.20f, 0.60f, 0.86f}},
        {{0, -1, 0}, {1, 0, 0}, {0, 0, 1}, {0.61f, 0.35f, 0.71f}},
    };
    const float corners[6][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, -1}, {1, 1}, {-1, 1}};

    std::array<float, 6 * 6 * 9> vertices{};
    size_t i = 0;
    for (const Face& face : faces) {
        for (const auto& corner : corners) {
            for (int axis = 0; axis < 3; ++axis) {
                vertices[i++] = 0.5f * (face.normal[axis] + corner[0] * face.u[axis] +
                                        corner[1] * face.v[axis]);
            }
            for (int axis = 0; axis < 3; ++axis)
                vertices[i++] = face.normal[axis];
            for (int axis = 0; axis < 3; ++axis)
                vertices[i++] = face.colour[axis];
        }
    }
    return vertices;
}

}  // namespace

bool GlScene::Init(GLADloadfunc load)
{
    m_usedBuiltinLoader = load == nullptr;
    const int version = load ? gladLoadGLContext(&m_gl, load) : gladLoaderLoadGLContext(&m_gl);
    if (version == 0) {
        m_error = "glad could not load the OpenGL functions";
        return false;
    }
    if (GLAD_VERSION_MAJOR(version) < 3 ||
        (GLAD_VERSION_MAJOR(version) == 3 && GLAD_VERSION_MINOR(version) < 3)) {
        m_error = "OpenGL 3.3 is required, this context provides " +
                  std::to_string(GLAD_VERSION_MAJOR(version)) + "." +
                  std::to_string(GLAD_VERSION_MINOR(version));
        return false;
    }

    const GLuint vertexShader = Compile(GL_VERTEX_SHADER, kVertexShader);
    const GLuint fragmentShader = Compile(GL_FRAGMENT_SHADER, kFragmentShader);
    if (!vertexShader || !fragmentShader)
        return false;

    m_program = m_gl.CreateProgram();
    m_gl.AttachShader(m_program, vertexShader);
    m_gl.AttachShader(m_program, fragmentShader);
    m_gl.LinkProgram(m_program);
    m_gl.DeleteShader(vertexShader);
    m_gl.DeleteShader(fragmentShader);

    GLint linked = GL_FALSE;
    m_gl.GetProgramiv(m_program, GL_LINK_STATUS, &linked);
    if (!linked) {
        char log[512] = "";
        m_gl.GetProgramInfoLog(m_program, sizeof(log), nullptr, log);
        m_error = std::string("Linking the shader program failed: ") + log;
        m_gl.DeleteProgram(m_program);
        m_program = 0;
        return false;
    }
    m_mvpLocation = m_gl.GetUniformLocation(m_program, "mvp");
    m_modelLocation = m_gl.GetUniformLocation(m_program, "model");

    const auto vertices = CubeVertices();
    m_gl.GenVertexArrays(1, &m_vertexArray);
    m_gl.BindVertexArray(m_vertexArray);
    m_gl.GenBuffers(1, &m_vertexBuffer);
    m_gl.BindBuffer(GL_ARRAY_BUFFER, m_vertexBuffer);
    m_gl.BufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(sizeof(vertices)), vertices.data(),
                    GL_STATIC_DRAW);
    const GLsizei stride = 9 * sizeof(float);
    for (GLuint attribute = 0; attribute < 3; ++attribute) {
        m_gl.EnableVertexAttribArray(attribute);
        m_gl.VertexAttribPointer(attribute, 3, GL_FLOAT, GL_FALSE, stride,
                                 reinterpret_cast<const void*>(attribute * 3 * sizeof(float)));
    }
    m_gl.BindVertexArray(0);
    return true;
}

GLuint GlScene::Compile(GLenum type, const char* source)
{
    const GLuint shader = m_gl.CreateShader(type);
    m_gl.ShaderSource(shader, 1, &source, nullptr);
    m_gl.CompileShader(shader);

    GLint compiled = GL_FALSE;
    m_gl.GetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (!compiled) {
        char log[512] = "";
        m_gl.GetShaderInfoLog(shader, sizeof(log), nullptr, log);
        m_error = std::string("Compiling a shader failed: ") + log;
        m_gl.DeleteShader(shader);
        return 0;
    }
    return shader;
}

void GlScene::Render(int width, int height, float angleX, float angleY)
{
    if (!IsOk() || width <= 0 || height <= 0)
        return;

    m_gl.Viewport(0, 0, width, height);
    m_gl.ClearColor(0.11f, 0.13f, 0.17f, 1.0f);
    m_gl.Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    m_gl.Enable(GL_DEPTH_TEST);

    const Matrix model = Multiply(RotationX(angleX), RotationY(angleY));
    const Matrix view = Translation(0, 0, -3);
    const Matrix projection =
        Perspective(0.8f, static_cast<float>(width) / static_cast<float>(height), 0.1f, 10.0f);
    const Matrix mvp = Multiply(projection, Multiply(view, model));

    m_gl.UseProgram(m_program);
    m_gl.UniformMatrix4fv(m_mvpLocation, 1, GL_FALSE, mvp.data());
    m_gl.UniformMatrix4fv(m_modelLocation, 1, GL_FALSE, model.data());
    m_gl.BindVertexArray(m_vertexArray);
    m_gl.DrawArrays(GL_TRIANGLES, 0, 36);
    m_gl.BindVertexArray(0);
    m_gl.UseProgram(0);
}

void GlScene::Destroy()
{
    if (m_program) {
        m_gl.DeleteProgram(m_program);
        m_gl.DeleteBuffers(1, &m_vertexBuffer);
        m_gl.DeleteVertexArrays(1, &m_vertexArray);
        m_program = m_vertexBuffer = m_vertexArray = 0;
    }
    if (m_usedBuiltinLoader && m_gl.GetString)
        gladLoaderUnloadGLContext(&m_gl);
    m_gl = GladGLContext{};
}

std::string GlScene::Describe() const
{
    if (!m_gl.GetString)
        return std::string();
    const auto text = [this](GLenum name) {
        const GLubyte* value = m_gl.GetString(name);
        return std::string(value ? reinterpret_cast<const char*>(value) : "?");
    };
    return text(GL_VENDOR) + " / " + text(GL_RENDERER) + " / OpenGL " + text(GL_VERSION);
}

}  // namespace wxshowcase::pages

#endif  // WXSHOWCASE_HAVE_OPENGL
