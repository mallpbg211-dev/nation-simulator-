#pragma once

#include "ns/core/app_state.hpp"

#include <cstdint>

namespace ns::platform
{

struct StorageTestResult
{
    ns::core::StorageTestStatus status = ns::core::StorageTestStatus::NotRun;
    std::uint32_t roundtrip_counter = 0;
};

// Writes and reads back a test file in app-private internal storage using raylib's
// Android file I/O (internalDataPath). Must be called after InitWindow().
StorageTestResult run_phase1_storage_roundtrip();

} // namespace ns::platform
