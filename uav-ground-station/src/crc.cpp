#include "gcs/crc.hpp"

namespace gcs {

void Crc16::accumulate(std::uint8_t byte) {
    std::uint8_t tmp = byte ^ static_cast<std::uint8_t>(crc_ & 0xFF);
    tmp ^= static_cast<std::uint8_t>(tmp << 4);
    crc_ = static_cast<std::uint16_t>((crc_ >> 8) ^ (tmp << 8) ^ (tmp << 3) ^ (tmp >> 4));
}

void Crc16::accumulate(const std::uint8_t* data, std::size_t len) {
    for (std::size_t i = 0; i < len; ++i) accumulate(data[i]);
}

}  // namespace gcs
