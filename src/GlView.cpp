// GlView.cpp — OpenGL 3.3 core-profile particle renderer.
// Author: Justin Rampulla
#include "GlView.h"
#include <cmath>
#include <stdexcept>
#include <string>
#include <glm/gtc/type_ptr.hpp>

namespace
{
const char* const kVertexShader = R"(#version 330 core
layout(location = 0) in vec3 aPosition;
layout(location = 1) in float aSpeed;
uniform mat4  uViewProj;
uniform float uPointScale;
out vec3 vColor;
void main()
{
    gl_Position  = uViewProj * vec4(aPosition, 1.0);
    // Perspective point size: nearer points are drawn larger.
    gl_PointSize = clamp(uPointScale / gl_Position.w, 2.0, 12.0);

    // Color by speed: blue (slow) -> orange (medium) -> near white (fast).
    float t = clamp(aSpeed / 1.3, 0.0, 1.0);
    vec3 slow = vec3(0.15, 0.35, 1.00);
    vec3 mid  = vec3(1.00, 0.45, 0.15);
    vec3 fast = vec3(1.00, 0.95, 0.75);
    vColor = t < 0.5 ? mix(slow, mid, 2.0 * t) : mix(mid, fast, 2.0 * t - 1.0);
}
)";

const char* const kFragmentShader = R"(#version 330 core
in  vec3 vColor;
out vec4 fragColor;
void main()
{
    // Turn each square point into a soft round dot.
    float d = length(gl_PointCoord - vec2(0.5));
    if (d > 0.5) discard;
    fragColor = vec4(vColor, 0.85 * (1.0 - smoothstep(0.3, 0.5, d)));
}
)";

GLuint compileShader(GLenum type, const char* source)
{
    const GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok)
    {
        char log[1024] = {};
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        glDeleteShader(shader);
        throw std::runtime_error(std::string("shader compile failed: ") + log);
    }
    return shader;
}
}  // namespace

ShaderProgram::ShaderProgram(const char* vertexSource, const char* fragmentSource)
{
    const GLuint vs = compileShader(GL_VERTEX_SHADER, vertexSource);
    GLuint fs = 0;
    try
    {
        fs = compileShader(GL_FRAGMENT_SHADER, fragmentSource);
    }
    catch (...)
    {
        glDeleteShader(vs);
        throw;
    }
    m_id = glCreateProgram();
    glAttachShader(m_id, vs);
    glAttachShader(m_id, fs);
    glLinkProgram(m_id);
    glDeleteShader(vs);
    glDeleteShader(fs);

    GLint ok = 0;
    glGetProgramiv(m_id, GL_LINK_STATUS, &ok);
    if (!ok)
    {
        char log[1024] = {};
        glGetProgramInfoLog(m_id, sizeof(log), nullptr, log);
        glDeleteProgram(m_id);
        throw std::runtime_error(std::string("shader link failed: ") + log);
    }
}

ShaderProgram::~ShaderProgram() { glDeleteProgram(m_id); }

VertexBuffer::VertexBuffer()
{
    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);
}

VertexBuffer::~VertexBuffer()
{
    glDeleteBuffers(1, &m_vbo);
    glDeleteVertexArrays(1, &m_vao);
}

GlView::GlView(std::size_t particleCount)
    : m_program(kVertexShader, kFragmentShader),
      m_scratch(particleCount * kFloatsPerVertex)
{
    glBindVertexArray(m_buffer.vao());
    glBindBuffer(GL_ARRAY_BUFFER, m_buffer.vbo());
    // Allocate the storage once; each frame only replaces its contents.
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(m_scratch.size() * sizeof(float)),
                 nullptr, GL_STREAM_DRAW);

    const GLsizei stride = kFloatsPerVertex * sizeof(float);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<const void*>(3 * sizeof(float)));
    glBindVertexArray(0);

    m_viewProjLoc = glGetUniformLocation(m_program.id(), "uViewProj");
    m_pointScaleLoc = glGetUniformLocation(m_program.id(), "uPointScale");

    // Additive blending makes dense regions glow; it is order independent,
    // so no depth test or sorting is needed.
    glEnable(GL_PROGRAM_POINT_SIZE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
}

void GlView::draw(const ParticleSet& p, const glm::mat4& viewProjection,
                  int width, int height)
{
    const std::size_t n = p.size();
    for (std::size_t i = 0; i < n; ++i)
    {
        float* v = &m_scratch[i * kFloatsPerVertex];
        v[0] = p.x[i];
        v[1] = p.y[i];
        v[2] = p.z[i];
        v[3] = std::sqrt(p.vx[i] * p.vx[i] + p.vy[i] * p.vy[i] + p.vz[i] * p.vz[i]);
    }

    glViewport(0, 0, width, height);
    glClearColor(0.01f, 0.01f, 0.03f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    // One upload per frame for all particles.
    glBindBuffer(GL_ARRAY_BUFFER, m_buffer.vbo());
    glBufferSubData(GL_ARRAY_BUFFER, 0,
                    static_cast<GLsizeiptr>(m_scratch.size() * sizeof(float)),
                    m_scratch.data());

    glUseProgram(m_program.id());
    glUniformMatrix4fv(m_viewProjLoc, 1, GL_FALSE, glm::value_ptr(viewProjection));
    // About 4 pixels at the default distance in a 720-pixel-tall window.
    glUniform1f(m_pointScaleLoc, 4.0f * 3.5f * static_cast<float>(height) / 720.0f);
    glBindVertexArray(m_buffer.vao());
    glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(n));
    glBindVertexArray(0);
}
