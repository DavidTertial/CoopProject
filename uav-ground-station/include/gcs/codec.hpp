#pragma once
#include <cstdint>
#include <optional>
#include <vector>

#include "gcs/messages.hpp"

namespace gcs {

constexpr std::uint8_t kStartByte = 0xFE;
constexpr std::size_t kHeaderLen = 6;  // start, len, seq, sys, comp, msgid
constexpr std::size_t kCrcLen = 2;

// Per-message seed mixed into the CRC (MAVLink's CRC_EXTRA) so a frame with a
// valid checksum but the wrong layout is still rejected.
std::optional<std::uint8_t> crc_extra(std::uint8_t msg_id);
std::optional<std::uint8_t> payload_length(std::uint8_t msg_id);

std::vector<std::uint8_t> encode(const Frame& frame);
std::optional<Payload> decode_payload(std::uint8_t msg_id, const std::uint8_t* data, std::size_t len);

}  // namespace gcs
