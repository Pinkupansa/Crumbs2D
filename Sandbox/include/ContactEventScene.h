#pragma once

#include "SandboxScene.h"
#include "SceneCamera.h"
#include "Crumbs2D/World/World.h"

#include <deque>
#include <string>
#include <vector>

// Contact and trigger events.
// Left click: spawn a shape. Right click: camera. Panel: event log, counters, delete buttons.
class ContactEventScene : public SandboxScene
{
public:
    void OnInit() override;
    void OnUpdate(float dt) override;
    void OnDraw() override;
    void OnImGuiRender() override;

private:
    struct TrackedBody
    {
        Crumbs2D::Body Body;
        const char* Name;
        float ContactFlash = 0.0f; // seconds left of highlight after a contact begins
        int TriggerOverlaps = 0;   // number of triggers this body is currently inside
        int TriggerOccupants = 0;  // for trigger bodies: number of colliders inside
    };

    void RebuildWorld();
    void AddBody(glm::vec2 position, bool circle, const char* name);
    void ProcessEvents();
    void Log(const std::string& line);
    int FindBody(const Crumbs2D::Collider& collider) const;
    const char* NameOf(const Crumbs2D::Collider& collider) const;
    void UpdateCameraNavigation();

    SceneCamera m_Camera;
    Crumbs2D::World m_World;
    std::vector<TrackedBody> m_Bodies;

    std::deque<std::string> m_Log;
    uint64_t m_StepIndex = 0;
    size_t m_ContactBeginCount = 0;
    size_t m_ContactEndCount = 0;
    size_t m_TriggerBeginCount = 0;
    size_t m_TriggerEndCount = 0;

    float m_Accumulator = 0.0f;
    bool m_Paused = false;
    bool m_SpawnCircles = true;
    bool m_LogContacts = true;
    bool m_LogTriggers = true;
    float m_Bounciness = 0.5f;

    static constexpr size_t kMaxLogLines = 200;
    static constexpr int kMaxStepsPerFrame = 4;
};