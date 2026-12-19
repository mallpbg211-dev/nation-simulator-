#include "ns/platform/save_storage.hpp"

#include "ns/core/log.hpp"
#include "ns/save/save_file_io.hpp"

#if defined(__ANDROID__)
#include <android_native_app_glue.h>
extern "C" struct android_app* GetAndroidApp(void);
#endif

namespace ns::platform
{

namespace
{
constexpr const char* kLogTag = "NS_SAVE";
} // namespace

const char* resolve_save_base_dir()
{
#if defined(__ANDROID__)
    struct android_app* app = GetAndroidApp();
    if (app != nullptr && app->activity != nullptr && app->activity->internalDataPath != nullptr)
    {
        return app->activity->internalDataPath;
    }
#endif
    return ".";
}

ns::save::SaveResult save_game_slot(int slot_index, const ns::save::SaveSnapshot& snapshot)
{
    const char* base = resolve_save_base_dir();
    const ns::save::SaveResult r = ns::save::write_save_slot_atomic(base, slot_index, snapshot);
    if (r.ok)
    {
        NS_LOG_I(kLogTag,
                 "Saved slot_%d.sav (country=%s, crc=0x%08X)",
                 slot_index,
                 snapshot.country_id,
                 static_cast<unsigned>(r.payload_crc32));
    }
    else
    {
        NS_LOG_E(kLogTag, "Save slot_%d FAILED: %s", slot_index, r.error);
    }
    return r;
}

ns::save::SaveResult load_game_slot(int slot_index,
                                    ns::save::SaveSnapshot& out_snapshot,
                                    ns::save::SaveHeaderSummary* out_summary)
{
    const char* base = resolve_save_base_dir();
    const ns::save::SaveResult r =
        ns::save::load_save_slot_with_fallback(base, slot_index, out_snapshot, out_summary);
    if (r.ok)
    {
        NS_LOG_I(kLogTag,
                 "Loaded slot_%d.sav (country=%s, backup=%d, crc=0x%08X)",
                 slot_index,
                 out_snapshot.country_id,
                 r.used_backup ? 1 : 0,
                 static_cast<unsigned>(r.payload_crc32));
    }
    else
    {
        NS_LOG_E(kLogTag, "Load slot_%d FAILED: %s", slot_index, r.error);
    }
    return r;
}

ns::save::SaveHeaderSummary peek_game_slot(int slot_index)
{
    return ns::save::peek_save_slot_summary(resolve_save_base_dir(), slot_index);
}

} // namespace ns::platform
