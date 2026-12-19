#include "ns/save/save_serializer.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace ns::save
{

namespace
{

constexpr char kMagic[4] = {'N', 'S', 'I', 'M'};
constexpr std::uint16_t kSectionTimeRng = 1U;
constexpr std::uint16_t kSectionPlayer = 2U;
constexpr std::uint16_t kSectionEconomy = 3U;
constexpr std::uint16_t kSectionGovernment = 4U;

SaveResult make_err(const char* msg)
{
    SaveResult r{};
    r.ok = false;
    std::snprintf(r.error, sizeof(r.error), "%s", (msg != nullptr) ? msg : "save error");
    return r;
}

class ByteWriter
{
public:
    ByteWriter(std::uint8_t* buf, std::size_t cap) : buf_(buf), cap_(cap) {}

    bool ok() const { return ok_; }
    std::size_t pos() const { return pos_; }

    void write_bytes(const void* src, std::size_t n)
    {
        if (!ok_ || pos_ + n > cap_)
        {
            ok_ = false;
            return;
        }
        std::memcpy(buf_ + pos_, src, n);
        pos_ += n;
    }

    void write_u8(std::uint8_t v) { write_bytes(&v, 1U); }

    void write_u16(std::uint16_t v)
    {
        std::uint8_t b[2]{
            static_cast<std::uint8_t>(v & 0xFFU),
            static_cast<std::uint8_t>((v >> 8) & 0xFFU),
        };
        write_bytes(b, 2U);
    }

    void write_u32(std::uint32_t v)
    {
        std::uint8_t b[4]{
            static_cast<std::uint8_t>(v & 0xFFU),
            static_cast<std::uint8_t>((v >> 8) & 0xFFU),
            static_cast<std::uint8_t>((v >> 16) & 0xFFU),
            static_cast<std::uint8_t>((v >> 24) & 0xFFU),
        };
        write_bytes(b, 4U);
    }

    void write_i32(std::int32_t v)
    {
        std::uint32_t u = 0U;
        std::memcpy(&u, &v, 4U);
        write_u32(u);
    }

    void write_u64(std::uint64_t v)
    {
        write_u32(static_cast<std::uint32_t>(v & 0xFFFFFFFFULL));
        write_u32(static_cast<std::uint32_t>((v >> 32) & 0xFFFFFFFFULL));
    }

    void write_f32(float v)
    {
        std::uint32_t u = 0U;
        std::memcpy(&u, &v, 4U);
        write_u32(u);
    }

    void write_fixed_str(const char* s, std::size_t fixed_bytes)
    {
        if (!ok_ || pos_ + fixed_bytes > cap_)
        {
            ok_ = false;
            return;
        }
        std::memset(buf_ + pos_, 0, fixed_bytes);
        if (s != nullptr && fixed_bytes > 1U)
        {
            const std::size_t len = std::min(std::strlen(s), fixed_bytes - 1U);
            std::memcpy(buf_ + pos_, s, len);
        }
        pos_ += fixed_bytes;
    }

    void patch_u32(std::size_t offset, std::uint32_t v)
    {
        if (offset + 4U > cap_)
        {
            ok_ = false;
            return;
        }
        buf_[offset + 0U] = static_cast<std::uint8_t>(v & 0xFFU);
        buf_[offset + 1U] = static_cast<std::uint8_t>((v >> 8) & 0xFFU);
        buf_[offset + 2U] = static_cast<std::uint8_t>((v >> 16) & 0xFFU);
        buf_[offset + 3U] = static_cast<std::uint8_t>((v >> 24) & 0xFFU);
    }

private:
    std::uint8_t* buf_ = nullptr;
    std::size_t cap_ = 0U;
    std::size_t pos_ = 0U;
    bool ok_ = true;
};

class ByteReader
{
public:
    ByteReader(const std::uint8_t* buf, std::size_t len) : buf_(buf), len_(len) {}

    bool ok() const { return ok_; }
    std::size_t pos() const { return pos_; }
    std::size_t remaining() const { return (pos_ <= len_) ? (len_ - pos_) : 0U; }

    bool read_bytes(void* dst, std::size_t n)
    {
        if (!ok_ || pos_ + n > len_)
        {
            ok_ = false;
            return false;
        }
        std::memcpy(dst, buf_ + pos_, n);
        pos_ += n;
        return true;
    }

    std::uint8_t read_u8()
    {
        std::uint8_t v = 0U;
        read_bytes(&v, 1U);
        return v;
    }

    std::uint16_t read_u16()
    {
        std::uint8_t b[2]{};
        if (!read_bytes(b, 2U)) return 0U;
        return static_cast<std::uint16_t>(b[0] | (static_cast<std::uint16_t>(b[1]) << 8));
    }

    std::uint32_t read_u32()
    {
        std::uint8_t b[4]{};
        if (!read_bytes(b, 4U)) return 0U;
        return static_cast<std::uint32_t>(b[0]) |
               (static_cast<std::uint32_t>(b[1]) << 8) |
               (static_cast<std::uint32_t>(b[2]) << 16) |
               (static_cast<std::uint32_t>(b[3]) << 24);
    }

    std::int32_t read_i32()
    {
        const std::uint32_t u = read_u32();
        std::int32_t s = 0;
        std::memcpy(&s, &u, 4U);
        return s;
    }

    std::uint64_t read_u64()
    {
        const std::uint64_t lo = read_u32();
        const std::uint64_t hi = read_u32();
        return lo | (hi << 32);
    }

    float read_f32()
    {
        const std::uint32_t u = read_u32();
        float f = 0.0f;
        std::memcpy(&f, &u, 4U);
        return f;
    }

    void read_fixed_str(char* dst, std::size_t dst_cap, std::size_t fixed_bytes)
    {
        if (!ok_ || pos_ + fixed_bytes > len_)
        {
            ok_ = false;
            return;
        }
        if (dst != nullptr && dst_cap > 0U)
        {
            const std::size_t copy_n = std::min(dst_cap - 1U, fixed_bytes);
            std::memcpy(dst, buf_ + pos_, copy_n);
            dst[copy_n] = '\0';
        }
        pos_ += fixed_bytes;
    }

    bool skip(std::size_t n)
    {
        if (!ok_ || pos_ + n > len_)
        {
            ok_ = false;
            return false;
        }
        pos_ += n;
        return true;
    }

private:
    const std::uint8_t* buf_ = nullptr;
    std::size_t len_ = 0U;
    std::size_t pos_ = 0U;
    bool ok_ = true;
};

} // namespace

std::uint32_t compute_crc32(const std::uint8_t* data, std::size_t len)
{
    if (data == nullptr && len > 0U)
    {
        return 0U;
    }
    std::uint32_t crc = 0xFFFFFFFFU;
    for (std::size_t i = 0U; i < len; ++i)
    {
        crc ^= static_cast<std::uint32_t>(data[i]);
        for (int b = 0; b < 8; ++b)
        {
            const std::uint32_t mask = static_cast<std::uint32_t>(-(static_cast<std::int32_t>(crc & 1U)));
            crc = (crc >> 1) ^ (0xEDB88320U & mask);
        }
    }
    return ~crc;
}

std::uint32_t compute_content_hash(std::size_t country_count,
                                   std::size_t speed_count,
                                   std::size_t bill_count)
{
    std::uint32_t h = 2166136261U;
    const std::uint32_t vals[3]{
        static_cast<std::uint32_t>(country_count),
        static_cast<std::uint32_t>(speed_count),
        static_cast<std::uint32_t>(bill_count),
    };
    for (std::uint32_t v : vals)
    {
        h ^= v;
        h *= 16777619U;
    }
    return h;
}

SaveResult serialize_snapshot(const SaveSnapshot& snapshot,
                              std::uint8_t* out_buf,
                              std::size_t out_cap,
                              std::size_t& out_len)
{
    out_len = 0U;
    if (out_buf == nullptr || out_cap < kSaveHeaderBytes + 64U)
    {
        return make_err("save buffer too small");
    }

    ByteWriter w(out_buf, out_cap);

    // Header (44 bytes total):
    // [0..3]   magic "NSIM" (4)
    // [4..5]   format_version u16 (2)
    // [6..7]   game_version u16 (2)
    // [8..11]  content_hash u32 (4)
    // [12..19] timestamp_unix u64 (8)
    // [20..27] country_id char[8] (8)
    // [28..31] play_time_sec f32 (4)
    // [32..35] payload_size u32 (4)
    // [36..39] payload_crc32 u32 (4)
    // [40..43] header_crc32 u32 (4, CRC over bytes [0..39])
    w.write_bytes(kMagic, 4U);
    w.write_u16(kCurrentSaveFormatVersion);
    w.write_u16(kCurrentGameVersion);
    w.write_u32(snapshot.content_hash);
    w.write_u64(snapshot.timestamp_unix);
    w.write_fixed_str(snapshot.country_id, 8U);
    w.write_f32(snapshot.sim.play_time_sec);
    const std::size_t off_payload_size = w.pos();
    w.write_u32(0U);
    const std::size_t off_payload_crc = w.pos();
    w.write_u32(0U);
    const std::size_t off_header_crc = w.pos();
    w.write_u32(0U);

    const std::size_t payload_start = w.pos();

    auto write_section = [&](std::uint16_t sec_id, std::uint16_t sec_ver, auto&& body_fn) {
        w.write_u16(sec_id);
        w.write_u16(sec_ver);
        const std::size_t size_off = w.pos();
        w.write_u32(0U);
        const std::size_t body_start = w.pos();
        body_fn();
        const std::size_t body_size = w.pos() - body_start;
        w.patch_u32(size_off, static_cast<std::uint32_t>(body_size));
    };

    // Section 1: Time & RNG
    write_section(kSectionTimeRng, 1U, [&]() {
        w.write_u64(snapshot.sim.rng_state);
        w.write_i32(snapshot.sim.year);
        w.write_i32(snapshot.sim.month);
        w.write_i32(snapshot.sim.day);
        w.write_i32(snapshot.sim.hour);
        w.write_f32(snapshot.sim.hour_progress);
        w.write_f32(snapshot.sim.fixed_accum_sec);
        w.write_f32(snapshot.sim.play_time_sec);
        w.write_u32(snapshot.sim.total_days_elapsed);
        w.write_u32(snapshot.sim.total_months_elapsed);
        w.write_u32(snapshot.active_speed_index);
        w.write_u32(snapshot.name_seed);
    });

    // Section 2: President & Player/Camera
    write_section(kSectionPlayer, 1U, [&]() {
        w.write_fixed_str(snapshot.president_name, 64U);
        w.write_f32(snapshot.player_pos.x);
        w.write_f32(snapshot.player_pos.y);
        w.write_f32(snapshot.player_pos.z);
        w.write_f32(snapshot.player_yaw_deg);
        w.write_u8(snapshot.run_toggled ? 1U : 0U);
        w.write_f32(snapshot.cam_yaw_deg);
        w.write_f32(snapshot.cam_pitch_deg);
        w.write_f32(snapshot.cam_dist);
    });

    // Section 3: Economy
    write_section(kSectionEconomy, 1U, [&]() {
        w.write_i32(snapshot.sim.budget_units);
        w.write_i32(snapshot.sim.base_revenue_units);
        w.write_i32(snapshot.sim.base_expense_units);
        w.write_i32(snapshot.sim.base_tax_rate_pct);
        w.write_i32(snapshot.sim.tax_rate_pct);
        w.write_i32(snapshot.sim.health_budget_pct);
        w.write_i32(snapshot.sim.education_budget_pct);
        w.write_u8(snapshot.sim.health_program_active ? 1U : 0U);
        w.write_u8(snapshot.sim.education_program_active ? 1U : 0U);
        w.write_i32(snapshot.sim.last_monthly_revenue);
        w.write_i32(snapshot.sim.last_monthly_expense);
        w.write_i32(snapshot.sim.last_monthly_net);
    });

    // Section 4: Government & Bills
    write_section(kSectionGovernment, 1U, [&]() {
        w.write_i32(snapshot.sim.approval);
        w.write_i32(snapshot.sim.stability);
        w.write_i32(snapshot.sim.parliament_total_seats);
        w.write_i32(snapshot.sim.coalition_seats);
        w.write_i32(snapshot.sim.briefing_cooldown_days);
        w.write_i32(snapshot.sim.last_approval_delta);
        w.write_i32(snapshot.sim.last_stability_delta);
        const std::uint32_t bill_n =
            static_cast<std::uint32_t>(std::min(snapshot.sim.bill_count, ns::sim::kMaxBills));
        w.write_u32(bill_n);
        for (std::uint32_t i = 0U; i < bill_n; ++i)
        {
            w.write_u8(static_cast<std::uint8_t>(snapshot.sim.bill_states[i]));
        }
    });

    if (!w.ok())
    {
        return make_err("save buffer overflow during serialization");
    }

    const std::size_t total_len = w.pos();
    const std::uint32_t payload_size = static_cast<std::uint32_t>(total_len - payload_start);
    const std::uint32_t payload_crc = compute_crc32(out_buf + payload_start, payload_size);

    w.patch_u32(off_payload_size, payload_size);
    w.patch_u32(off_payload_crc, payload_crc);

    const std::uint32_t header_crc = compute_crc32(out_buf, off_header_crc);
    w.patch_u32(off_header_crc, header_crc);

    out_len = total_len;
    SaveResult res{};
    res.ok = true;
    res.payload_crc32 = payload_crc;
    return res;
}

SaveResult inspect_save_header(const std::uint8_t* data,
                               std::size_t len,
                               SaveHeaderSummary& out_summary)
{
    out_summary = SaveHeaderSummary{};
    if (data == nullptr || len < kSaveHeaderBytes)
    {
        return make_err("file simpanan terlalu kecil atau rusak");
    }
    if (std::memcmp(data, kMagic, 4U) != 0)
    {
        return make_err("header magic bukan NSIM");
    }

    const std::uint32_t computed_hcrc = compute_crc32(data, 40U);
    ByteReader r(data, len);
    r.skip(4U);
    const std::uint16_t fmt_ver = r.read_u16();
    (void)r.read_u16(); // game_version
    const std::uint32_t content_hash = r.read_u32();
    const std::uint64_t ts = r.read_u64();
    char country_id[8]{};
    r.read_fixed_str(country_id, sizeof(country_id), 8U);
    const float play_time = r.read_f32();
    const std::uint32_t payload_size = r.read_u32();
    const std::uint32_t payload_crc = r.read_u32();
    const std::uint32_t stored_hcrc = r.read_u32();

    if (stored_hcrc != computed_hcrc)
    {
        return make_err("header CRC tidak cocok (file korup)");
    }
    if (fmt_ver == 0U || fmt_ver > kCurrentSaveFormatVersion)
    {
        return make_err("versi format simpanan tidak didukung (lebih baru)");
    }
    if (kSaveHeaderBytes + static_cast<std::size_t>(payload_size) > len)
    {
        return make_err("ukuran payload simpanan terpotong");
    }
    const std::uint32_t computed_pcrc =
        compute_crc32(data + kSaveHeaderBytes, static_cast<std::size_t>(payload_size));
    if (computed_pcrc != payload_crc)
    {
        return make_err("payload CRC tidak cocok (data korup)");
    }

    out_summary.valid = true;
    out_summary.format_version = fmt_ver;
    out_summary.content_hash = content_hash;
    out_summary.timestamp_unix = ts;
    std::memcpy(out_summary.country_id, country_id, sizeof(out_summary.country_id));
    out_summary.play_time_sec = play_time;
    out_summary.payload_crc32 = payload_crc;

    SaveResult ok{};
    ok.ok = true;
    ok.payload_crc32 = payload_crc;
    return ok;
}

SaveResult deserialize_snapshot(const std::uint8_t* data,
                                std::size_t len,
                                SaveSnapshot& out_snapshot,
                                SaveHeaderSummary* out_summary)
{
    out_snapshot = SaveSnapshot{};
    SaveHeaderSummary summary{};
    SaveResult hres = inspect_save_header(data, len, summary);
    if (!hres.ok)
    {
        return hres;
    }
    if (out_summary != nullptr)
    {
        *out_summary = summary;
    }

    out_snapshot.content_hash = summary.content_hash;
    out_snapshot.timestamp_unix = summary.timestamp_unix;
    std::memcpy(out_snapshot.country_id, summary.country_id, sizeof(out_snapshot.country_id));

    ByteReader r(data + kSaveHeaderBytes, len - kSaveHeaderBytes);
    bool seen_time = false;
    bool seen_player = false;
    bool seen_econ = false;
    bool seen_gov = false;

    while (r.remaining() >= 8U)
    {
        const std::uint16_t sec_id = r.read_u16();
        const std::uint16_t sec_ver = r.read_u16();
        const std::uint32_t sec_size = r.read_u32();
        if (sec_size > r.remaining())
        {
            return make_err("ukuran section melebihi payload");
        }
        const std::size_t sec_end = r.pos() + static_cast<std::size_t>(sec_size);

        if (sec_id == kSectionTimeRng && sec_ver == 1U)
        {
            out_snapshot.sim.rng_state = r.read_u64();
            out_snapshot.sim.year = r.read_i32();
            out_snapshot.sim.month = r.read_i32();
            out_snapshot.sim.day = r.read_i32();
            out_snapshot.sim.hour = r.read_i32();
            out_snapshot.sim.hour_progress = r.read_f32();
            out_snapshot.sim.fixed_accum_sec = r.read_f32();
            out_snapshot.sim.play_time_sec = r.read_f32();
            out_snapshot.sim.total_days_elapsed = r.read_u32();
            out_snapshot.sim.total_months_elapsed = r.read_u32();
            out_snapshot.active_speed_index = r.read_u32();
            out_snapshot.name_seed = r.read_u32();
            seen_time = r.ok();
        }
        else if (sec_id == kSectionPlayer && sec_ver == 1U)
        {
            r.read_fixed_str(out_snapshot.president_name, sizeof(out_snapshot.president_name), 64U);
            out_snapshot.player_pos.x = r.read_f32();
            out_snapshot.player_pos.y = r.read_f32();
            out_snapshot.player_pos.z = r.read_f32();
            out_snapshot.player_yaw_deg = r.read_f32();
            out_snapshot.run_toggled = (r.read_u8() != 0U);
            out_snapshot.cam_yaw_deg = r.read_f32();
            out_snapshot.cam_pitch_deg = r.read_f32();
            out_snapshot.cam_dist = r.read_f32();
            seen_player = r.ok();
        }
        else if (sec_id == kSectionEconomy && sec_ver == 1U)
        {
            out_snapshot.sim.budget_units = r.read_i32();
            out_snapshot.sim.base_revenue_units = r.read_i32();
            out_snapshot.sim.base_expense_units = r.read_i32();
            out_snapshot.sim.base_tax_rate_pct = r.read_i32();
            out_snapshot.sim.tax_rate_pct = r.read_i32();
            out_snapshot.sim.health_budget_pct = r.read_i32();
            out_snapshot.sim.education_budget_pct = r.read_i32();
            out_snapshot.sim.health_program_active = (r.read_u8() != 0U);
            out_snapshot.sim.education_program_active = (r.read_u8() != 0U);
            out_snapshot.sim.last_monthly_revenue = r.read_i32();
            out_snapshot.sim.last_monthly_expense = r.read_i32();
            out_snapshot.sim.last_monthly_net = r.read_i32();
            seen_econ = r.ok();
        }
        else if (sec_id == kSectionGovernment && sec_ver == 1U)
        {
            out_snapshot.sim.approval = r.read_i32();
            out_snapshot.sim.stability = r.read_i32();
            out_snapshot.sim.parliament_total_seats = r.read_i32();
            out_snapshot.sim.coalition_seats = r.read_i32();
            out_snapshot.sim.briefing_cooldown_days = r.read_i32();
            out_snapshot.sim.last_approval_delta = r.read_i32();
            out_snapshot.sim.last_stability_delta = r.read_i32();
            const std::uint32_t bill_n = r.read_u32();
            out_snapshot.sim.bill_count = std::min<std::size_t>(bill_n, ns::sim::kMaxBills);
            for (std::uint32_t i = 0U; i < bill_n; ++i)
            {
                const std::uint8_t bs = r.read_u8();
                if (i < ns::sim::kMaxBills)
                {
                    out_snapshot.sim.bill_states[i] = static_cast<ns::sim::BillStatus>(
                        (bs <= static_cast<std::uint8_t>(ns::sim::BillStatus::Rejected)) ? bs : 0U);
                }
            }
            seen_gov = r.ok();
        }

        if (!r.ok() || r.pos() > sec_end)
        {
            return make_err("section corrupt during decode");
        }
        if (r.pos() < sec_end)
        {
            r.skip(sec_end - r.pos());
        }
    }

    if (!seen_time || !seen_player || !seen_econ || !seen_gov)
    {
        return make_err("section simpanan wajib tidak lengkap");
    }

    return hres;
}

} // namespace ns::save
