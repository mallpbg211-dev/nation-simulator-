#pragma once

#include "ns/save/save_types.hpp"

#include <cstddef>
#include <cstdint>

namespace ns::save
{

// Standard IEEE 802.3 CRC-32.
std::uint32_t compute_crc32(const std::uint8_t* data, std::size_t len);

// Computes deterministic content hash from loaded country/sim/time data counts & schemas.
std::uint32_t compute_content_hash(std::size_t country_count,
                                   std::size_t speed_count,
                                   std::size_t bill_count);

// Serializes snapshot into explicit little-endian versioned binary format with header & payload CRCs.
SaveResult serialize_snapshot(const SaveSnapshot& snapshot,
                              std::uint8_t* out_buf,
                              std::size_t out_cap,
                              std::size_t& out_len);

// Validates magic, format_version, header_crc32, payload_size, payload_crc32, and decodes sections.
SaveResult deserialize_snapshot(const std::uint8_t* data,
                                std::size_t len,
                                SaveSnapshot& out_snapshot,
                                SaveHeaderSummary* out_summary = nullptr);

// Validates header + payload CRCs without failing if only peeking summary metadata.
SaveResult inspect_save_header(const std::uint8_t* data,
                               std::size_t len,
                               SaveHeaderSummary& out_summary);

} // namespace ns::save
