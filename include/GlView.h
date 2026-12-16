// GlView.h — the View: draws particle positions as GL_POINTS. It only reads the
// Model's data and never advances the physics.
// Author: Justin (ECE 4122)
#pragma once
#include <vector>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include "ParticleSet.h"

// Owns the linked shader program (RAII).
class ShaderProgram
{
public:
    ShaderProgram(const char* vertexSource, const char* fragmentSource);
    ~ShaderProgram();
    ShaderProgram(const ShaderProgram&) = delete;
    ShaderProgram& operator=(const ShaderProgram&) = delete;
    GLuint id() const { return m_id; }

private:
    GLuint m_id = 0;
};

// Owns one vertex array object and its vertex buffer (RAII).
class VertexBuffer
{
public:
    VertexBuffer();
    ~VertexBuffer();
    VertexBuffer(const VertexBuffer&) = delete;
    VertexBuffer& operator=(const VertexBuffer&) = delete;
    GLuint vao() const { return m_vao; }
    GLuint vbo() const { return m_vbo; }

private:
    GLuint m_vao = 0;
    GLuint m_vbo = 0;
};

// Requires a current OpenGL 3.3 context for its whole lifetime.
class GlView
{
public:
    explicit GlView(std::size_t particleCount);
    void draw(const ParticleSet& p, const glm::mat4& viewProjection,
              int width, int height);

private:
    static constexpr int kFloatsPerVertex = 4;  // x, y, z, speed

    ShaderProgram      m_program;
    VertexBuffer       m_buffer;
    std::vector<float> m_scratch;  // interleaved copy, uploaded once per frame
    GLint              m_viewProjLoc = -1;
    GLint              m_pointScaleLoc = -1;
};
