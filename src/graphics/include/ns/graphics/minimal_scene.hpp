#pragma once

#include "ns/core/app_state.hpp"

namespace ns::graphics
{

// Runs the minimal landscape scene (Phase 1 cube, FPS, file R/W test, pause/resume
// plus Phase 2 Step 1 multi-touch input HUD).
int run_phase1_scene(ns::core::Phase1AppState& state);

} // namespace ns::graphics
