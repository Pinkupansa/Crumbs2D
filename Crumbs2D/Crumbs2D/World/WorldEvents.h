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

// The visitor may be a trigger too.
struct WorldTriggerBeginEvent
{
    Collider Trigger;
    Collider Visitor;
};

struct WorldTriggerEndEvent
{
    Collider Trigger;
    Collider Visitor;
};

struct WorldEvents
{
    std::vector<WorldContactBeginEvent> ContactBegin;
    std::vector<WorldContactEndEvent> ContactEnd;
    std::vector<WorldTriggerBeginEvent> TriggerBegin;
    std::vector<WorldTriggerEndEvent> TriggerEnd;
};
} // namespace Crumbs2D