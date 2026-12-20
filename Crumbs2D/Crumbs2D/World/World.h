#pragma once
#include "glm/vec2.hpp"
#include "Crumbs2D/World/Body.h"
#include "Crumbs2D/World/Collider.h"
#include "Crumbs2D/World/WorldEvents.h"
#include <memory>
#include <vector>
#include <functional>
#include <optional>
#include <cstdint>
namespace Crumbs2D
{
struct BodyStorage;
struct ColliderStorage;
struct Id;
struct ColliderColumns;
struct RaycastInfo;
class Ray;
template <typename TColumns> class RowView;
class BroadPhase;
class NarrowPhase;
class ContactSolver;
class EventReporter;

struct PhysicsSettings
{
    glm::vec2 Gravity = {0, 0};
    float RestitutionThreshold = 1.0f;
};

struct SolverSettings
{
    float DeltaTime = 1.0f / 60.0f;
    int Iterations = 10;
    float Beta = 0.2f;
    float Slop = 0.005f;
};

struct ContactInfo
{
    Collider First;
    Collider Second;
    glm::vec2 Normal = {0.0f, 0.0f};
    uint32_t PointCount = 0;
    glm::vec2 Points[2] = {};
    float Separations[2] = {};
    uint32_t FeatureIDs[2] = {};
};

class World
{
public:
    explicit World(const SolverSettings& solverSettings = SolverSettings{});
    ~World();

    World(World&&) noexcept;
    World& operator=(World&&) noexcept;
    World(const World&) = delete;
    World& operator=(const World&) = delete;

private:
    std::unique_ptr<BodyStorage> m_Bodies;
    std::unique_ptr<ColliderStorage> m_Colliders;
    std::unique_ptr<BroadPhase> m_BroadPhase;
    std::unique_ptr<NarrowPhase> m_NarrowPhase;
    std::unique_ptr<ContactSolver> m_ContactSolver;
    std::unique_ptr<EventReporter> m_EventReporter;
    SolverSettings m_SolverSettings;

    std::vector<Id> m_DirtyBodies;
    std::vector<Id> m_DirtyColliders;
    std::vector<Id> m_PendingBodies;
    std::vector<Id> m_PendingColliders;
    std::vector<Id> m_BodiesToDestroy;
    std::vector<Id> m_CollidersToDestroy;

    WorldEvents m_Events;

private:
    friend class Body;
    friend class Collider;
    friend class BroadPhase;

    bool IsValid(const Body& body) const;
    bool IsValid(const Collider& collider) const;

    // The only way for handles to write: defined in WorldWrites.h, they mark what the write invalidates.
    template <auto Member, typename T> void SetBodyValue(Id body, const T& value);
    template <auto Member, typename T> void SetColliderValue(Id collider, const T& value);

    Collider AllocateCollider(Id body, const ColliderGeometry& geometry, const Transform& localTransform);
    void RequestDestroyBody(Id body);
    void RequestDestroyCollider(Id collider);
    void EnsureSynchronized();

    void MarkBodyDirty(Id body, uint8_t flags);
    void MarkColliderDirty(Id collider, uint8_t flags);

    void ApplyPendingChanges();
    void SynchronizeDirty();
    void SynchronizeColliders();
    void RefreshColliderPlacement(RowView<ColliderColumns> collider);
    void RecalculateMassData(Id body);
    void ConvertEvents();
    Collider MakeCollider(Id id);
    template <typename F> void ForEachColliderOf(Id body, F&& f) const;
    template <typename F> void ForEachRayHit(const Ray& ray, F&& f);

public:
    Crumbs2D::PhysicsSettings PhysicsSettings;

public:
    void Step();
    Body CreateBody();
    void DeleteBody(const Body& body);
    // Inverse of Body::GetId and Collider::GetId. The result may be invalid: check IsValid() before using it.
    Body GetBody(uint64_t id);
    Collider GetCollider(uint64_t id);
    const SolverSettings& GetSolverSettings() const { return m_SolverSettings; }

    bool ValidateInvariants() const;

    std::vector<std::pair<Collider, Collider>> GetCandidatePairs();
    void ForEachBroadPhaseNode(const std::function<void(const AABB&, uint16_t height, bool isLeaf)>& f) const;
    bool ValidateBroadPhase() const;
    std::vector<ContactInfo> GetContacts() const;

    const WorldEvents& GetEvents() { return m_Events; }

    // Ray casts ignore triggers and colliders that are pending or being destroyed. A ray starting inside a
    // collider does not hit it.
    std::optional<RaycastInfo> Raycast(const Ray& ray);
    // Every hit, sorted by distance along the ray.
    std::vector<RaycastInfo> RaycastAll(const Ray& ray);
};
} // namespace Crumbs2D