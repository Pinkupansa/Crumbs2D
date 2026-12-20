#include "SandboxApp.h"
#include "SandboxScene.h"
#include "ExampleScene.h"
#include "BroadPhaseScene.h"
#include "StressScene.h"
#include "ContactScene.h"
#include "ContactEventScene.h"
#include "Crumbs2D.h"
#include "SolverScene.h"

int main()
{

    SandboxApp app(std::make_unique<SolverScene>());
    app.Run();
}