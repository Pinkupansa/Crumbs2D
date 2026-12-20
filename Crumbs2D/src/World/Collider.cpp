#include "Crumbs2D/World/Collider.h"

#include "Crumbs2D/World/Body.h"
#include "Storage/ColliderStorage.h"
#include "Crumbs2D/World/World.h"
#include "World/WorldWrites.h"
#include "Geometry/ShapeFunctions.h"

#include <cassert>

namespace Crumbs2D
{
template <typename T> const T& Collider::Value(Column<T> ColliderColumns::* column) const
{
    assert(m_World != nullptr && "Collider is not attached to a world");
    return m_World->m_Colliders->Get({m_Handle, m_Generation}, column);
}

bool Collider::IsValid() const { return m_World != nullptr && m_World->IsValid(*this); }

uint64_t Collider::GetId() const
{
    return m_World != nullptr ? (static_cast<uint64_t>(m_Generation) << 32) | (static_cast<uint64_t>(m_Handle) + 1) : 0;
}

Body Collider::GetBody() const
{
    const Id owner = Value(&ColliderColumns::Body);
    return Body(owner.Handle, owner.Generation, m_World);
}

Transform Collider::GetLocalTransform() const { return Value(&ColliderColumns::LocalTransform); }

void Collider::SetLocalTransform(const Transform& localTransform) const
{ m_World->SetColliderValue<&ColliderColumns::LocalTransform>({m_Handle, m_Generation}, localTransform); }

glm::vec2 Collider::GetLocalPosition() const { return GetLocalTransform().Position; }

void Collider::SetLocalPosition(glm::vec2 position) const
{
    Transform local = GetLocalTransform();
    local.Position = position;
    SetLocalTransform(local);
}

float Collider::GetLocalRotation() const { return GetLocalTransform().Rotation; }

void Collider::SetLocalRotation(float rotation) const
{
    Transform local = GetLocalTransform();
    local.Rotation = rotation;
    SetLocalTransform(local);
}

glm::vec2 Collider::GetLocalCenter() const
{ return Transform::ApplyToPoint(GetLocalTransform(), Shape::ComputeCenter(GetGeometry())); }

Transform Collider::GetWorldTransform() const
{
    m_World->EnsureSynchronized();
    return Value(&ColliderColumns::WorldTransform);
}
glm::vec2 Collider::GetWorldPosition() const { return GetWorldTransform().Position; }
float Collider::GetWorldRotation() const { return GetWorldTransform().Rotation; }

AABB Collider::GetAABB() const
{
    m_World->EnsureSynchronized();
    return Value(&ColliderColumns::AABB);
}

float Collider::GetFrictionCoefficient() const { return Value(&ColliderColumns::FrictionCoefficient); }

void Collider::SetFrictionCoefficient(float frictionCoefficient) const
{ m_World->SetColliderValue<&ColliderColumns::FrictionCoefficient>({m_Handle, m_Generation}, frictionCoefficient); }

const ColliderGeometry& Collider::GetGeometry() const { return Value(&ColliderColumns::Geometry); }

void Collider::SetIsTrigger(bool trigger) const
{ m_World->SetColliderValue<&ColliderColumns::IsTrigger>({m_Handle, m_Generation}, trigger); }
bool Collider::GetIsTrigger() const { return Value(&ColliderColumns::IsTrigger); }
void Collider::SetBounciness(float bounciness) const
{ m_World->SetColliderValue<&ColliderColumns::Bounciness>({m_Handle, m_Generation}, bounciness); }
float Collider::GetBounciness() const { return Value(&ColliderColumns::Bounciness); }
} // namespace Crumbs2D