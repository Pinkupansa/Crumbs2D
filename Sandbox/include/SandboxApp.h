#pragma once

#include "Crumbs2D.h"
#include "SandboxScene.h"

#include <memory>

class SandboxApp
{
public:
    explicit SandboxApp(std::unique_ptr<SandboxScene> scene);

    void Run();

private:
    std::unique_ptr<SandboxScene> m_Scene;
};