#include "ns/core/app_state.hpp"
#include "ns/core/log.hpp"
#include "ns/graphics/minimal_scene.hpp"

int main(int /*argc*/, char* /*argv*/[])
{
    NS_LOG_I("NS_MAIN", "Starting NATION SIMULATOR (Phase 2 Steps 2-3)");
    ns::core::Phase1AppState state;
    return ns::graphics::run_phase1_scene(state);
}
