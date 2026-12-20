#pragma once
#include "Collision/Contact.h"
#include <unordered_set>
#include "Storage/ColliderStorage.h"
namespace Crumbs2D
{
struct ContactBeginEvent
{
    Id First;
    Id Second;
    glm::vec2 Normal;
    glm::vec2 Points[2];
    uint16_t PointCount;
};
struct ContactEndEvent
{
    Id First;
    Id Second;
};

struct TriggerBeginEvent
{
    Id Trigger;
    Id Visitor;
};

struct TriggerEndEvent
{
    Id Trigger;
    Id Visitor;
};

struct ContactRecord
{
    ColliderPair Colliders;
    bool IsTrigger;
    // Stored at begin: at end, a destroyed collider can no longer be asked whether it is a trigger.
    bool FirstIsTrigger;
};

class EventReporter
{
public:
    std::vector<ContactRecord> m_RecordSwapchain[2];
    std::unordered_set<uint64_t> m_KeySwapchain[2];

    std::vector<TriggerBeginEvent> m_TriggerBeginEvents;
    std::vector<TriggerEndEvent> m_TriggerEndEvents;
    std::vector<ContactBeginEvent> m_ContactBeginEvents;
    std::vector<ContactEndEvent> m_ContactEndEvents;

    uint16_t m_CurrentSwapchainIndex = 0;

public:
    void RecordNewEvents(const ColliderStorage& colliderStorage, const std::vector<Contact>& contacts);

    std::vector<TriggerBeginEvent>& GetTriggerBeginEvents();
    std::vector<TriggerEndEvent>& GetTriggerEndEvents();
    std::vector<ContactBeginEvent>& GetContactBeginEvents();
    std::vector<ContactEndEvent>& GetContactEndEvents();
};
} // namespace Crumbs2D