#pragma once

#include "ns/save/save_types.hpp"

namespace ns::platform
{

// Returns writable base directory (Android internalDataPath on Android, "." on desktop).
const char* resolve_save_base_dir();

ns::save::SaveResult save_game_slot(int slot_index, const ns::save::SaveSnapshot& snapshot);
ns::save::SaveResult load_game_slot(int slot_index,
                                    ns::save::SaveSnapshot& out_snapshot,
                                    ns::save::SaveHeaderSummary* out_summary = nullptr);
ns::save::SaveHeaderSummary peek_game_slot(int slot_index);

} // namespace ns::platform
