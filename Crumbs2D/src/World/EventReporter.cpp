#include "World/EventReporter.h"

namespace Crumbs2D
{

bool IsPenetration(const Contact& contact)
{
    for (int i = 0; i < contact.Manifold.PointCount; i++)
        if (contact.Manifold.Points[i].Separation <= 0)
            return true;

    return false;
}
void EventReporter::RecordNewEvents(const ColliderStorage& colliderStorage, const std::vector<Contact>& contacts)
{
    m_ContactBeginEvents.clear();
    m_ContactEndEvents.clear();
    m_TriggerBeginEvents.clear();
    m_TriggerEndEvents.clear();

    const std::vector<ContactRecord>& oldRecords = m_RecordSwapchain[m_CurrentSwapchainIndex];
    const std::unordered_set<uint64_t>& oldKeys = m_KeySwapchain[m_CurrentSwapchainIndex];
    m_CurrentSwapchainIndex = (m_CurrentSwapchainIndex + 1) % 2;
    std::vector<ContactRecord>& currentRecords = m_RecordSwapchain[m_CurrentSwapchainIndex];
    std::unordered_set<uint64_t>& currentKeys = m_KeySwapchain[m_CurrentSwapchainIndex];
    currentRecords.clear();
    currentKeys.clear();

    for (const Contact& contact : contacts)
    {

        const bool firstIsTrigger = colliderStorage.Get(contact.Colliders.First(), &ColliderColumns::IsTrigger);
        const bool isTrigger =
            firstIsTrigger || colliderStorage.Get(contact.Colliders.Second(), &ColliderColumns::IsTrigger);
        if (isTrigger && !IsPenetration(contact))
            continue;

        const uint64_t key = contact.Colliders.MakePairKey();
        currentRecords.push_back({contact.Colliders, isTrigger, firstIsTrigger});
        currentKeys.insert(key);

        if (oldKeys.contains(key))
            continue;

        if (isTrigger)
            m_TriggerBeginEvents.push_back(
                firstIsTrigger ? TriggerBeginEvent{contact.Colliders.First(), contact.Colliders.Second()}
                               : TriggerBeginEvent{contact.Colliders.Second(), contact.Colliders.First()}
            );
        else
        {
            ContactBeginEvent event;
            event.First = contact.Colliders.First();
            event.Second = contact.Colliders.Second();
            event.Normal = contact.Manifold.Normal;
            event.PointCount = contact.Manifold.PointCount;
            for (uint32_t i = 0; i < event.PointCount; i++)
                event.Points[i] = contact.Manifold.Points[i].Position;
            m_ContactBeginEvents.push_back(event);
        }
    }

    for (const ContactRecord& record : oldRecords)
    {
        if (currentKeys.contains(record.Colliders.MakePairKey()))
            continue;

        if (record.IsTrigger)
            m_TriggerEndEvents.push_back(
                record.FirstIsTrigger ? TriggerEndEvent{record.Colliders.First(), record.Colliders.Second()}
                                      : TriggerEndEvent{record.Colliders.Second(), record.Colliders.First()}
            );
        else
            m_ContactEndEvents.push_back({record.Colliders.First(), record.Colliders.Second()});
    }
}
std::vector<TriggerBeginEvent>& EventReporter::GetTriggerBeginEvents() { return m_TriggerBeginEvents; }
std::vector<TriggerEndEvent>& EventReporter::GetTriggerEndEvents() { return m_TriggerEndEvents; }
std::vector<ContactBeginEvent>& EventReporter::GetContactBeginEvents() { return m_ContactBeginEvents; }
std::vector<ContactEndEvent>& EventReporter::GetContactEndEvents() { return m_ContactEndEvents; }
} // namespace Crumbs2D