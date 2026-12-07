#pragma once
#include <cstddef>
#include <cstdint>

namespace gcs {

// CRC-16/MCRF4XX (X.25 accumulate), the checksum family used by MAVLink.
class Crc16 {
public:
    void accumulate(std::uint8_t byte);
    void accumulate(const std::uint8_t* data, std::size_t len);
    std::uint16_t value() const { return crc_; }
    void reset() { crc_ = 0xFFFF; }

private:
    std::uint16_t crc_ = 0xFFFF;
};

}  // namespace gcs
