#include "ns/platform/storage_test.hpp"

#include "ns/core/log.hpp"

#include <raylib.h>

#include <cstdint>

namespace ns::platform
{

namespace
{

constexpr const char* kLogTag = "NS_PLATFORM";
constexpr const char* kTestFileName = "phase1_rw_test.txt";

} // namespace

StorageTestResult run_phase1_storage_roundtrip()
{
    StorageTestResult result;

    std::uint32_t next_counter = 1;
    if (char* existing = LoadFileText(kTestFileName); existing != nullptr)
    {
        std::uint32_t prev_counter = 0;
        if (ns::core::parse_storage_payload(existing, prev_counter))
        {
            next_counter = prev_counter + 1U;
        }
        UnloadFileText(existing);
    }

    char write_buf[ns::core::kStoragePayloadCapacity] = {};
    if (!ns::core::format_storage_payload(next_counter, write_buf, sizeof(write_buf)))
    {
        NS_LOG_E(kLogTag, "Storage test failed: unable to format payload");
        result.status = ns::core::StorageTestStatus::Failed;
        return result;
    }

    if (!SaveFileText(kTestFileName, write_buf))
    {
        NS_LOG_E(kLogTag, "Storage test failed: SaveFileText(%s) returned false", kTestFileName);
        result.status = ns::core::StorageTestStatus::Failed;
        return result;
    }

    char* read_back = LoadFileText(kTestFileName);
    if (read_back == nullptr)
    {
        NS_LOG_E(kLogTag, "Storage test failed: LoadFileText(%s) returned null", kTestFileName);
        result.status = ns::core::StorageTestStatus::Failed;
        return result;
    }

    std::uint32_t read_counter = 0;
    const bool parsed_ok = ns::core::parse_storage_payload(read_back, read_counter);
    UnloadFileText(read_back);

    if (!parsed_ok || read_counter != next_counter)
    {
        NS_LOG_E(kLogTag,
                 "Storage test failed: mismatch (expected=%u, parsed=%u, ok=%d)",
                 static_cast<unsigned>(next_counter),
                 static_cast<unsigned>(read_counter),
                 parsed_ok ? 1 : 0);
        result.status = ns::core::StorageTestStatus::Failed;
        return result;
    }

    result.status = ns::core::StorageTestStatus::Passed;
    result.roundtrip_counter = read_counter;
    NS_LOG_I(kLogTag,
             "Storage R/W PASS: file=%s counter=%u",
             kTestFileName,
             static_cast<unsigned>(read_counter));
    return result;
}

} // namespace ns::platform
