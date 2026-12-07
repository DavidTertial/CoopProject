#include "gcs/crc.hpp"
#include "test_framework.hpp"

#include <string>

TEST("CRC-16/MCRF4XX matches the published check value") {
    // Standard check: CRC of ASCII "123456789" is 0x6F91 for this algorithm.
    const std::string s = "123456789";
    gcs::Crc16 crc;
    crc.accumulate(reinterpret_cast<const std::uint8_t*>(s.data()), s.size());
    CHECK_EQ(crc.value(), 0x6F91);
}

TEST("CRC reset returns to the initial seed") {
    gcs::Crc16 crc;
    crc.accumulate(0x42);
    crc.reset();
    CHECK_EQ(crc.value(), 0xFFFF);
}
