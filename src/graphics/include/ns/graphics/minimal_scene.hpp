#pragma once

#include "ns/core/app_state.hpp"

namespace ns::graphics
{

// Runs the Phase 1 minimal landscape scene (rotating 3D cube, FPS HUD,
// pause/resume handling, and startup + tap-to-retest file write/read check).
int run_phase1_scene(ns::core::Phase1AppState& state);

} // namespace ns::graphics
