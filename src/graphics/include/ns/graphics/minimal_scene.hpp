#pragma once

#include "ns/core/app_state.hpp"

namespace ns::graphics
{

// Runs the landscape test scene (Phase 2 input, orbit camera, capsule character,
// collapsible debug HUD, and Phase 1 cube/file R/W/pause checks).
int run_phase1_scene(ns::core::Phase1AppState& state);

} // namespace ns::graphics
