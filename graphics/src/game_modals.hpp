#pragma once

#include "ns/character/player_controller.hpp"
#include "ns/country/country_select_state.hpp"
#include "ns/country/country_types.hpp"
#include "ns/input/input_frame.hpp"
#include "ns/sim/game_simulation.hpp"
#include "ns/world/city_world.hpp"

namespace ns::graphics
{

enum class ActiveModalKind : std::uint8_t
{
    None = 0,
    PauseMenu = 1,
    LandmarkDecision = 2,
};

struct ModalUiState
{
    ActiveModalKind kind = ActiveModalKind::None;
    std::size_t active_landmark_index = 0;
    char feedback_msg[96]{};
    bool feedback_ok = true;
};

enum class ModalActionResult : std::uint8_t
{
    None = 0,
    CloseModal = 1,
    SaveRequested = 2,
    ReturnToCountrySelect = 3,
    PolicyMutated = 4,
};

void draw_city_minimap(const ns::world::CityWorld& world,
                       const ns::character::PlayerController& player,
                       const ns::input::TouchLayout& touch_layout);

// Draws active modal inside safe area; returns up to `max_rects` hit rects to block world input.
void draw_active_modal(const ModalUiState& modal,
                       const ns::world::CityMapData& city,
                       const ns::country::CountrySessionState& session,
                       const ns::sim::GameSimulation& sim,
                       const ns::input::TouchLayout& touch_layout,
                       ns::input::Rect& out_panel_rect);

ModalActionResult handle_modal_tap(ModalUiState& modal,
                                   const ns::world::CityMapData& city,
                                   ns::sim::GameSimulation& sim,
                                   const ns::input::TouchLayout& touch_layout,
                                   float tap_x,
                                   float tap_y);

} // namespace ns::graphics
