#pragma once
#include "Crumbs2D/Geometry/Geometry.h"
#include "Crumbs2D/Math/AABB.h"
#include "Crumbs2D/Math/CrumbsMath.h"
#include "Crumbs2D/Math/Ray.h"
#include "Crumbs2D/Math/Transform.h"
#include "Core/Constants.h"
#include <glm/vec2.hpp>
#include <glm/geometric.hpp>
#include <cassert>
#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>

namespace Crumbs2D::Shape
{
inline float ComputeArea(const ColliderGeometry& geometry)
{
    switch (geometry.GetType())
    {
        case ShapeType::Circle: {
            const float r = geometry.AsCircle().Radius;
            return PI * r * r;
        }
        case ShapeType::Box: {
            const glm::vec2 h = geometry.AsBox().HalfExtents;
            return 4.0f * h.x * h.y;
        }
    }
    return 0.0f;
}

// Center of the shape in its own frame.
inline glm::vec2 ComputeCenter(const ColliderGeometry& geometry)
{
    switch (geometry.GetType())
    {
        case ShapeType::Circle:
        case ShapeType::Box:
            return {0.0f, 0.0f};
    }
    return {0.0f, 0.0f};
}

// Moment of inertia per unit density, around the shape's center.
inline float ComputeUnitInertia(const ColliderGeometry& geometry)
{
    switch (geometry.GetType())
    {
        case ShapeType::Circle: {
            const float r = geometry.AsCircle().Radius;
            return 0.5f * PI * r * r * r * r;
        }
        case ShapeType::Box: {
            const glm::vec2 h = geometry.AsBox().HalfExtents;
            return ComputeArea(geometry) * (h.x * h.x + h.y * h.y) / 3.0f;
        }
    }
    return 0.0f;
}

inline AABB RecomputeAABB(const ColliderGeometry& geometry, const Transform& worldTransform)
{
    float globalRotation = worldTransform.Rotation;
    glm::vec2 globalPosition = worldTransform.Position;
    switch (geometry.GetType())
    {
        case ShapeType::Box: {
            glm::vec2 h = geometry.AsBox().HalfExtents;
            float absin = fabs(sin(globalRotation));
            float abcos = fabs(cos(globalRotation));
            glm::vec2 extent = {abcos * h.x + absin * h.y, absin * h.x + abcos * h.y};
            return AABB(globalPosition - extent, globalPosition + extent);
        }

        case ShapeType::Circle: {
            glm::vec2 extent = glm::vec2(geometry.AsCircle().Radius);
            return AABB(globalPosition - extent, globalPosition + extent);
        }
        default:
            assert(false);
            return AABB({0, 0}, {0, 0});
    }
}

// First point where the ray enters the shape. A ray starting inside the shape does not hit it.
inline std::optional<RayHit> TestRay(const ColliderGeometry& geometry, const Transform& worldTransform, const Ray& ray)
{
    const float c = std::cos(worldTransform.Rotation);
    const float s = std::sin(worldTransform.Rotation);
    const glm::vec2 toOrigin = ray.GetOrigin() - worldTransform.Position;
    const glm::vec2 worldDirection = ray.GetDirection();
    const glm::vec2 origin = {c * toOrigin.x + s * toOrigin.y, -s * toOrigin.x + c * toOrigin.y};
    const glm::vec2 d = {c * worldDirection.x + s * worldDirection.y, -s * worldDirection.x + c * worldDirection.y};

    float distance = 0.0f;
    glm::vec2 normal = {0.0f, 0.0f};
    switch (geometry.GetType())
    {
        case ShapeType::Box: {
            const glm::vec2 h = geometry.AsBox().HalfExtents;
            float enter = -std::numeric_limits<float>::max();
            float exit = std::numeric_limits<float>::max();
            int enterAxis = 0;
            for (int axis = 0; axis < 2; axis++)
            {
                if (std::abs(d[axis]) < EPSILON)
                {
                    if (std::abs(origin[axis]) > h[axis])
                        return std::nullopt;
                    continue;
                }
                const float sign = d[axis] > 0.0f ? 1.0f : -1.0f;
                const float nearFace = (-sign * h[axis] - origin[axis]) / d[axis];
                const float farFace = (sign * h[axis] - origin[axis]) / d[axis];
                if (nearFace > enter)
                {
                    enter = nearFace;
                    enterAxis = axis;
                }
                exit = std::min(exit, farFace);
            }
            if (enter < 0.0f || enter > exit || enter > ray.GetLength())
                return std::nullopt;
            distance = enter;
            normal[enterAxis] = d[enterAxis] > 0.0f ? -1.0f : 1.0f;
            break;
        }
        case ShapeType::Circle: {
            const float radius = geometry.AsCircle().Radius;
            if (glm::dot(origin, origin) < radius * radius)
                return std::nullopt;
            const float closestDistance = -glm::dot(origin, d);
            const glm::vec2 closestPoint = origin + closestDistance * d;
            const float halfChordSquared = radius * radius - glm::dot(closestPoint, closestPoint);
            if (halfChordSquared < 0.0f)
                return std::nullopt;
            distance = closestDistance - std::sqrt(halfChordSquared);
            if (distance < 0.0f || distance > ray.GetLength())
                return std::nullopt;
            normal = (origin + distance * d) / radius;
            break;
        }
        default:
            assert(false);
            return std::nullopt;
    }

    return RayHit{
        distance,
        ray.GetOrigin() + distance * worldDirection,
        {c * normal.x - s * normal.y, s * normal.x + c * normal.y}
    };
}
} // namespace Crumbs2D::Shape
