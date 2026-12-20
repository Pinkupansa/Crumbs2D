#pragma once
#include <glm/vec2.hpp>
#include <glm/geometric.hpp>
#include <cassert>

namespace Crumbs2D
{
// Segment from Origin to Origin + Length * Direction. Direction is always unit length.
class Ray
{
private:
    glm::vec2 m_Origin;
    glm::vec2 m_Direction;
    float m_Length;

public:
    Ray(glm::vec2 origin, glm::vec2 direction, float length)
        : m_Origin(origin), m_Direction(glm::normalize(direction)), m_Length(length)
    {
        assert(glm::dot(direction, direction) > 0.0f && "Ray direction must be non-zero");
        assert(length >= 0.0f && "Ray length must be non-negative");
    }

    glm::vec2 GetOrigin() const { return m_Origin; }
    glm::vec2 GetDirection() const { return m_Direction; }
    float GetLength() const { return m_Length; }
    glm::vec2 GetEnd() const { return m_Origin + m_Length * m_Direction; }
};

// Where a ray enters a shape, in world space. Distance is measured along the ray, in [0, Length].
struct RayHit
{
    float Distance = 0.0f;
    glm::vec2 Point = {0.0f, 0.0f};
    glm::vec2 Normal = {0.0f, 0.0f};
};
} // namespace Crumbs2D
