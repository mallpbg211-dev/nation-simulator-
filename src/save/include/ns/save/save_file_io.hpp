#pragma once

#include "ns/save/save_types.hpp"

namespace ns::save
{

// Crash-safe slot write under <base_dir>/saves/:
// 1) serialize to memory, 2) write slot_1.sav.tmp + fflush + fsync,
// 3) backup existing slot_1.sav -> slot_1.sav.bak, 4) rename .tmp -> slot_1.sav.
SaveResult write_save_slot_atomic(const char* base_dir,
                                  int slot_index,
                                  const SaveSnapshot& snapshot);

// Loads slot_N.sav; if missing or CRC check fails, automatically falls back to slot_N.sav.bak.
SaveResult load_save_slot_with_fallback(const char* base_dir,
                                        int slot_index,
                                        SaveSnapshot& out_snapshot,
                                        SaveHeaderSummary* out_summary = nullptr);

// Reads & validates header summary (trying primary then .bak) for the main menu Load button.
SaveHeaderSummary peek_save_slot_summary(const char* base_dir, int slot_index);

} // namespace ns::save
