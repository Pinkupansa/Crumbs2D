
#pragma once
#include <glm/vec2.hpp>
#include "Crumbs2D/World/Collider.h"
#include "Crumbs2D/Math/Ray.h"
namespace Crumbs2D
{

struct RaycastInfo
{
    Collider HitCollider;
    glm::vec2 ContactPoint = {0.0f, 0.0f};
    glm::vec2 Normal = {0.0f, 0.0f};
    float Distance = 0.0f;
};

} // namespace Crumbs2D