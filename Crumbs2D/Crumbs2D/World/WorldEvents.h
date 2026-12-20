#pragma once
#include "Crumbs2D/World/Collider.h"

#include <glm/vec2.hpp>

#include <vector>

namespace Crumbs2D
{
struct WorldContactBeginEvent
{
    Collider First;
    Collider Second;
    glm::vec2 Normal;
    glm::vec2 Point;
};

struct WorldContactEndEvent
{
    Collider First;
    Collider Second;
};

struct WorldTriggerBeginEvent
{
    Collider First;
    Collider Second;
};

struct WorldTriggerEndEvent
{
    Collider First;
    Collider Second;
};

struct WorldEvents
{
    std::vector<WorldContactBeginEvent> ContactBegin;
    std::vector<WorldContactEndEvent> ContactEnd;
    std::vector<WorldTriggerBeginEvent> TriggerBegin;
    std::vector<WorldTriggerEndEvent> TriggerEnd;
};
} // namespace Crumbs2D