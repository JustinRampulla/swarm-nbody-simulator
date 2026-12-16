// OrbitCamera.h — camera that orbits a movable target (z is up; the disk lies in x-y).
// Author: Justin (ECE 4122)
#pragma once
#include <algorithm>
#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class OrbitCamera
{
public:
    // Angles are in radians. Pitch is clamped so the view never flips over a pole.
    void rotate(float dYaw, float dPitch)
    {
        m_yaw += dYaw;
        m_pitch = std::clamp(m_pitch + dPitch, -1.5f, 1.5f);
    }

    // Positive 'ticks' (scroll up) moves closer.
    void zoom(float ticks)
    {
        m_distance = std::clamp(m_distance * std::pow(0.9f, ticks), 0.2f, 50.0f);
    }

    // Move the orbit target along the camera's right and up axes, and world z.
    // The step scales with distance so it feels the same at any zoom level.
    void pan(float right, float up, float lift)
    {
        const glm::vec3 forward = glm::normalize(-offset());
        const glm::vec3 r = glm::normalize(glm::cross(forward, glm::vec3(0, 0, 1)));
        const glm::vec3 u = glm::cross(r, forward);
        m_target += m_distance * (right * r + up * u + lift * glm::vec3(0, 0, 1));
    }

    glm::mat4 viewProjection(float aspect) const
    {
        const glm::mat4 proj = glm::perspective(glm::radians(45.0f), aspect, 0.01f, 200.0f);
        const glm::mat4 view = glm::lookAt(m_target + offset(), m_target, glm::vec3(0, 0, 1));
        return proj * view;
    }

private:
    // Vector from the target to the eye (spherical coordinates).
    glm::vec3 offset() const
    {
        return m_distance * glm::vec3(std::cos(m_pitch) * std::cos(m_yaw),
                                      std::cos(m_pitch) * std::sin(m_yaw),
                                      std::sin(m_pitch));
    }

    float     m_yaw = -1.5708f;
    float     m_pitch = 0.9f;
    float     m_distance = 3.5f;
    glm::vec3 m_target{0.0f};
};
