#include "ContactEventScene.h"

#include "RLInput.h"
#include "RLRenderer.h"

#include "imgui.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace
{
const DrawColor kStaticColor = {150, 150, 150, 255};
const DrawColor kDynamicColor = {90, 170, 255, 255};
const DrawColor kContactColor = {255, 210, 60, 255};
const DrawColor kInsideTriggerColor = {120, 230, 120, 255};
const DrawColor kTriggerIdleColor = {200, 120, 255, 255};
const DrawColor kTriggerActiveColor = {255, 80, 200, 255};

constexpr float kContactFlashDuration = 0.25f;
} // namespace

void ContactEventScene::OnInit()
{
    m_Camera.SetZoom(40.0f);
    m_Camera.SetPosition({0.0f, 5.0f});
    RebuildWorld();
}

void ContactEventScene::RebuildWorld()
{
    m_World = Crumbs2D::World{Crumbs2D::SolverSettings{}};
    m_World.PhysicsSettings.Gravity = {0.0f, -9.81f};
    m_Bodies.clear();
    m_Log.clear();
    m_StepIndex = 0;
    m_ContactBeginCount = m_ContactEndCount = m_TriggerBeginCount = m_TriggerEndCount = 0;
    m_Accumulator = 0.0f;

    Crumbs2D::Body ground = m_World.CreateBody();
    ground.SetIsStatic(true);
    ground.SetPosition({0.0f, -0.5f});
    ground.AddCollider(Crumbs2D::ColliderGeometry::MakeBox({{12.0f, 0.5f}}));
    m_Bodies.push_back({ground, "Ground"});

    // A static trigger zone in the middle of the scene.
    Crumbs2D::Body zone = m_World.CreateBody();
    zone.SetIsStatic(true);
    zone.SetPosition({0.0f, 3.0f});
    zone.AddCollider(Crumbs2D::ColliderGeometry::MakeBox({{2.5f, 1.5f}})).SetIsTrigger(true);
    m_Bodies.push_back({zone, "Zone"});

    // A dynamic ball carrying a trigger "aura" around it: the aura must not change its mass or collide.
    Crumbs2D::Body sentinel = m_World.CreateBody();
    sentinel.SetPosition({-6.0f, 6.0f});
    sentinel.SetVelocity({3.0f, 0.0f});
    sentinel.AddCollider(Crumbs2D::ColliderGeometry::MakeCircle({0.4f}));
    sentinel.AddCollider(Crumbs2D::ColliderGeometry::MakeCircle({1.5f})).SetIsTrigger(true);
    m_Bodies.push_back({sentinel, "Sentinel"});

    AddBody({-1.0f, 8.0f}, false, "Box A");
    AddBody({0.5f, 10.0f}, true, "Ball B");
    AddBody({4.0f, 7.0f}, false, "Box C");
}

void ContactEventScene::AddBody(glm::vec2 position, bool circle, const char* name)
{
    Crumbs2D::Body body = m_World.CreateBody();
    body.SetPosition(position);
    Crumbs2D::Collider collider = circle ? body.AddCollider(Crumbs2D::ColliderGeometry::MakeCircle({0.5f}))
                                         : body.AddCollider(Crumbs2D::ColliderGeometry::MakeBox({{0.5f, 0.5f}}));
    collider.SetBounciness(m_Bounciness);
    m_Bodies.push_back({body, name});
}

int ContactEventScene::FindBody(const Crumbs2D::Collider& collider) const
{
    if (!collider.IsValid())
        return -1;
    const Crumbs2D::Body body = collider.GetBody();
    for (size_t i = 0; i < m_Bodies.size(); ++i)
        if (m_Bodies[i].Body == body)
            return static_cast<int>(i);
    return -1;
}

const char* ContactEventScene::NameOf(const Crumbs2D::Collider& collider) const
{
    const int index = FindBody(collider);
    return index >= 0 ? m_Bodies[static_cast<size_t>(index)].Name : "(destroyed)";
}

void ContactEventScene::Log(const std::string& line)
{
    m_Log.push_front(line);
    if (m_Log.size() > kMaxLogLines)
        m_Log.pop_back();
}

void ContactEventScene::ProcessEvents()
{
    const Crumbs2D::WorldEvents& events = m_World.GetEvents();
    char line[160];

    for (const Crumbs2D::WorldContactBeginEvent& event : events.ContactBegin)
    {
        ++m_ContactBeginCount;
        for (const Crumbs2D::Collider& collider : {event.First, event.Second})
            if (const int index = FindBody(collider); index >= 0)
                m_Bodies[static_cast<size_t>(index)].ContactFlash = kContactFlashDuration;
        if (m_LogContacts)
        {
            std::snprintf(
                line,
                sizeof(line),
                "[%llu] contact begin  %s / %s  at (%.2f, %.2f)",
                static_cast<unsigned long long>(m_StepIndex),
                NameOf(event.First),
                NameOf(event.Second),
                static_cast<double>(event.Point.x),
                static_cast<double>(event.Point.y)
            );
            Log(line);
        }
    }

    for (const Crumbs2D::WorldContactEndEvent& event : events.ContactEnd)
    {
        ++m_ContactEndCount;
        if (m_LogContacts)
        {
            std::snprintf(
                line,
                sizeof(line),
                "[%llu] contact end    %s / %s",
                static_cast<unsigned long long>(m_StepIndex),
                NameOf(event.First),
                NameOf(event.Second)
            );
            Log(line);
        }
    }

    auto applyTrigger = [&](const Crumbs2D::Collider& first, const Crumbs2D::Collider& second, int delta) {
        for (const Crumbs2D::Collider& collider : {first, second})
        {
            const int index = FindBody(collider);
            if (index < 0)
                continue;
            TrackedBody& tracked = m_Bodies[static_cast<size_t>(index)];
            if (collider.GetIsTrigger())
                tracked.TriggerOccupants = std::max(0, tracked.TriggerOccupants + delta);
            else
                tracked.TriggerOverlaps = std::max(0, tracked.TriggerOverlaps + delta);
        }
    };

    for (const Crumbs2D::WorldTriggerBeginEvent& event : events.TriggerBegin)
    {
        ++m_TriggerBeginCount;
        applyTrigger(event.Trigger, event.Visitor, +1);
        if (m_LogTriggers)
        {
            std::snprintf(
                line,
                sizeof(line),
                "[%llu] trigger enter  %s / %s",
                static_cast<unsigned long long>(m_StepIndex),
                NameOf(event.Trigger),
                NameOf(event.Visitor)
            );
            Log(line);
        }
    }

    for (const Crumbs2D::WorldTriggerEndEvent& event : events.TriggerEnd)
    {
        ++m_TriggerEndCount;
        applyTrigger(event.Trigger, event.Visitor, -1);
        if (m_LogTriggers)
        {
            std::snprintf(
                line,
                sizeof(line),
                "[%llu] trigger exit   %s / %s",
                static_cast<unsigned long long>(m_StepIndex),
                NameOf(event.Trigger),
                NameOf(event.Visitor)
            );
            Log(line);
        }
    }
}

void ContactEventScene::OnUpdate(float dt)
{
    UpdateCameraNavigation();
    RLRenderer::SetCamera(m_Camera);

    if (!RLInput::IsMouseCapturedByUI() && RLInput::IsMouseButtonPressed(InputMouseButton::Left))
    {
        static int spawnCounter = 0;
        static char names[64][16];
        char* name = names[spawnCounter % 64];
        std::snprintf(name, 16, "Spawn %d", spawnCounter++);
        AddBody(m_Camera.ScreenToWorld(RLInput::GetMousePosition()), m_SpawnCircles, name);
    }

    for (TrackedBody& tracked : m_Bodies)
        tracked.ContactFlash = std::max(0.0f, tracked.ContactFlash - dt);

    if (m_Paused)
        return;

    // Events are only valid until the next Step: read them after every step, not once per frame.
    const float stepDuration = m_World.GetSolverSettings().DeltaTime;
    m_Accumulator += dt;
    int steps = 0;
    while (m_Accumulator >= stepDuration && steps < kMaxStepsPerFrame)
    {
        m_World.Step();
        ++m_StepIndex;
        ProcessEvents();
        m_Accumulator -= stepDuration;
        ++steps;
    }
    if (steps == kMaxStepsPerFrame)
        m_Accumulator = 0.0f;
}

void ContactEventScene::OnDraw()
{
    for (const TrackedBody& tracked : m_Bodies)
    {
        if (!tracked.Body.IsValid())
            continue;

        for (const Crumbs2D::Collider& collider : tracked.Body.GetColliders())
        {
            DrawColor color;
            if (collider.GetIsTrigger())
                color = tracked.TriggerOccupants > 0 ? kTriggerActiveColor : kTriggerIdleColor;
            else if (tracked.ContactFlash > 0.0f)
                color = kContactColor;
            else if (tracked.TriggerOverlaps > 0)
                color = kInsideTriggerColor;
            else
                color = tracked.Body.IsStatic() ? kStaticColor : kDynamicColor;

            const Crumbs2D::ColliderGeometry& geometry = collider.GetGeometry();
            const Crumbs2D::Transform xf = collider.GetWorldTransform();
            switch (geometry.GetType())
            {
                case Crumbs2D::ShapeType::Circle:
                    RLRenderer::DrawCircle(xf.Position, geometry.AsCircle().Radius, color);
                    if (!collider.GetIsTrigger())
                        RLRenderer::DrawSegment(
                            xf.Position, xf.Position + geometry.AsCircle().Radius * xf.Right(), color
                        );
                    break;
                case Crumbs2D::ShapeType::Box:
                    RLRenderer::DrawBox(xf.Position, geometry.AsBox().HalfExtents, xf.Rotation, color);
                    break;
            }
        }
    }
}

void ContactEventScene::OnImGuiRender()
{
    ImGui::Begin("Contact events");

    ImGui::SeparatorText("Counters");
    ImGui::Text(
        "Contact begin : %zu   end : %zu   (open : %lld)",
        m_ContactBeginCount,
        m_ContactEndCount,
        static_cast<long long>(m_ContactBeginCount) - static_cast<long long>(m_ContactEndCount)
    );
    ImGui::Text(
        "Trigger enter : %zu   exit : %zu   (open : %lld)",
        m_TriggerBeginCount,
        m_TriggerEndCount,
        static_cast<long long>(m_TriggerBeginCount) - static_cast<long long>(m_TriggerEndCount)
    );
    ImGui::TextDisabled("Open counts must never go negative, and return to 0 when everything separates.");

    ImGui::SeparatorText("Simulation");
    ImGui::Checkbox("Pause", &m_Paused);
    ImGui::SameLine();
    if (ImGui::Button("Step") && m_Paused)
    {
        m_World.Step();
        ++m_StepIndex;
        ProcessEvents();
    }
    ImGui::Checkbox("Spawn circles (else boxes)", &m_SpawnCircles);
    ImGui::SliderFloat("Bounciness of spawned shapes", &m_Bounciness, 0.0f, 1.0f);

    // Destroying a body that is in contact or inside a trigger must produce end events.
    if (ImGui::Button("Delete last dynamic body"))
    {
        for (auto it = m_Bodies.rbegin(); it != m_Bodies.rend(); ++it)
            if (it->Body.IsValid() && !it->Body.IsStatic())
            {
                m_World.DeleteBody(it->Body);
                Log(std::string("[user] deleted ") + it->Name);
                break;
            }
    }
    ImGui::SameLine();
    if (ImGui::Button("Reset"))
        RebuildWorld();

    ImGui::SeparatorText("Log (newest first)");
    ImGui::Checkbox("Contacts", &m_LogContacts);
    ImGui::SameLine();
    ImGui::Checkbox("Triggers", &m_LogTriggers);
    ImGui::SameLine();
    if (ImGui::Button("Clear"))
        m_Log.clear();

    ImGui::BeginChild("##log", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders);
    for (const std::string& line : m_Log)
        ImGui::TextUnformatted(line.c_str());
    ImGui::EndChild();

    ImGui::End();
}

void ContactEventScene::UpdateCameraNavigation()
{
    m_Camera.SetViewport(RLRenderer::GetViewportSize());

    if (RLInput::IsMouseCapturedByUI())
        return;

    if (RLInput::IsMouseButtonDown(InputMouseButton::Right))
        m_Camera.Pan(RLInput::GetMouseDelta());

    const float wheel = RLInput::GetMouseWheel();
    if (wheel != 0.0f)
        m_Camera.ZoomAt(RLInput::GetMousePosition(), std::pow(1.1f, wheel));
}