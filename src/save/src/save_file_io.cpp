#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include "ns/save/save_file_io.hpp"
#include "ns/save/save_serializer.hpp"

#include <cerrno>
#include <cstdio>
#include <sys/stat.h>
#include <unistd.h>

namespace ns::save
{

namespace
{

void build_slot_paths(const char* base_dir,
                      int slot_index,
                      char* out_dir,
                      std::size_t dir_cap,
                      char* out_main,
                      std::size_t main_cap,
                      char* out_tmp,
                      std::size_t tmp_cap,
                      char* out_bak,
                      std::size_t bak_cap)
{
    const char* root = (base_dir != nullptr && base_dir[0] != '\0') ? base_dir : ".";
    std::snprintf(out_dir, dir_cap, "%.460s/saves", root);
    std::snprintf(out_main, main_cap, "%.460s/saves/slot_%d.sav", root, slot_index);
    std::snprintf(out_tmp, tmp_cap, "%.460s/saves/slot_%d.sav.tmp", root, slot_index);
    std::snprintf(out_bak, bak_cap, "%.460s/saves/slot_%d.sav.bak", root, slot_index);
}

bool read_entire_file(const char* path, std::uint8_t* dst, std::size_t cap, std::size_t& out_len)
{
    out_len = 0U;
    std::FILE* f = std::fopen(path, "rb");
    if (f == nullptr)
    {
        return false;
    }
    const std::size_t n = std::fread(dst, 1U, cap, f);
    const int err = std::ferror(f);
    std::fclose(f);
    if (err != 0 || n == 0U)
    {
        return false;
    }
    out_len = n;
    return true;
}

bool file_exists_nonempty(const char* path)
{
    struct stat st{};
    return (::stat(path, &st) == 0 && st.st_size > 0);
}

} // namespace

SaveResult write_save_slot_atomic(const char* base_dir,
                                  int slot_index,
                                  const SaveSnapshot& snapshot)
{
    SaveResult res{};
    std::uint8_t buf[kMaxSaveBufferBytes]{};
    std::size_t len = 0U;
    res = serialize_snapshot(snapshot, buf, sizeof(buf), len);
    if (!res.ok)
    {
        return res;
    }

    char dir_path[512]{};
    char main_path[512]{};
    char tmp_path[512]{};
    char bak_path[512]{};
    build_slot_paths(base_dir,
                     slot_index,
                     dir_path,
                     sizeof(dir_path),
                     main_path,
                     sizeof(main_path),
                     tmp_path,
                     sizeof(tmp_path),
                     bak_path,
                     sizeof(bak_path));

    if (::mkdir(dir_path, 0700) != 0 && errno != EEXIST)
    {
        res.ok = false;
        std::snprintf(res.error, sizeof(res.error), "gagal membuat direktori saves");
        return res;
    }

    std::FILE* f = std::fopen(tmp_path, "wb");
    if (f == nullptr)
    {
        res.ok = false;
        std::snprintf(res.error, sizeof(res.error), "gagal membuka file sementara .tmp");
        return res;
    }

    const std::size_t written = std::fwrite(buf, 1U, len, f);
    const int flush_rc = std::fflush(f);
    const int sync_rc = ::fsync(fileno(f));
    const int close_rc = std::fclose(f);
    (void)sync_rc;

    if (written != len || flush_rc != 0 || close_rc != 0)
    {
        std::remove(tmp_path);
        res.ok = false;
        std::snprintf(res.error, sizeof(res.error), "gagal menulis/flush file .tmp");
        return res;
    }

    if (file_exists_nonempty(main_path))
    {
        std::remove(bak_path);
        std::rename(main_path, bak_path);
    }

    if (std::rename(tmp_path, main_path) != 0)
    {
        std::remove(tmp_path);
        res.ok = false;
        std::snprintf(res.error, sizeof(res.error), "gagal rename .tmp -> .sav");
        return res;
    }

    res.ok = true;
    return res;
}

SaveResult load_save_slot_with_fallback(const char* base_dir,
                                        int slot_index,
                                        SaveSnapshot& out_snapshot,
                                        SaveHeaderSummary* out_summary)
{
    char dir_path[512]{};
    char main_path[512]{};
    char tmp_path[512]{};
    char bak_path[512]{};
    build_slot_paths(base_dir,
                     slot_index,
                     dir_path,
                     sizeof(dir_path),
                     main_path,
                     sizeof(main_path),
                     tmp_path,
                     sizeof(tmp_path),
                     bak_path,
                     sizeof(bak_path));

    std::uint8_t buf[kMaxSaveBufferBytes]{};
    std::size_t len = 0U;

    SaveResult primary_err{};
    if (read_entire_file(main_path, buf, sizeof(buf), len))
    {
        SaveResult r = deserialize_snapshot(buf, len, out_snapshot, out_summary);
        if (r.ok)
        {
            if (out_summary != nullptr) out_summary->from_backup = false;
            return r;
        }
        primary_err = r;
    }
    else
    {
        std::snprintf(primary_err.error, sizeof(primary_err.error), "file simpanan belum ada");
    }

    if (read_entire_file(bak_path, buf, sizeof(buf), len))
    {
        SaveResult rb = deserialize_snapshot(buf, len, out_snapshot, out_summary);
        if (rb.ok)
        {
            rb.used_backup = true;
            if (out_summary != nullptr) out_summary->from_backup = true;
            return rb;
        }
    }

    return primary_err;
}

SaveHeaderSummary peek_save_slot_summary(const char* base_dir, int slot_index)
{
    char dir_path[512]{};
    char main_path[512]{};
    char tmp_path[512]{};
    char bak_path[512]{};
    build_slot_paths(base_dir,
                     slot_index,
                     dir_path,
                     sizeof(dir_path),
                     main_path,
                     sizeof(main_path),
                     tmp_path,
                     sizeof(tmp_path),
                     bak_path,
                     sizeof(bak_path));

    std::uint8_t buf[kMaxSaveBufferBytes]{};
    std::size_t len = 0U;
    SaveHeaderSummary summary{};

    if (read_entire_file(main_path, buf, sizeof(buf), len))
    {
        if (inspect_save_header(buf, len, summary).ok)
        {
            summary.from_backup = false;
            return summary;
        }
    }
    if (read_entire_file(bak_path, buf, sizeof(buf), len))
    {
        if (inspect_save_header(buf, len, summary).ok)
        {
            summary.from_backup = true;
            return summary;
        }
    }
    return SaveHeaderSummary{};
}

} // namespace ns::save
