#include "gcs/codec.hpp"
#include "gcs/parser.hpp"
#include "test_framework.hpp"

using namespace gcs;

namespace {
Frame position_frame(std::uint8_t seq, std::int32_t lat, std::int32_t lon, std::int32_t alt) {
    return Frame{seq, 1, 1, GlobalPosition{lat, lon, alt}};
}
}  // namespace

TEST("Encoded frame has start byte, length, header and CRC") {
    auto bytes = encode(Frame{7, 1, 1, Heartbeat{FlightMode::Auto, true}});
    CHECK_EQ(bytes.size(), kHeaderLen + 2 + kCrcLen);
    CHECK_EQ(bytes[0], kStartByte);
    CHECK_EQ(bytes[1], 2);
    CHECK_EQ(bytes[2], 7);
    CHECK_EQ(bytes[5], static_cast<std::uint8_t>(MsgId::Heartbeat));
}

TEST("Round trip: every message type decodes to what was encoded") {
    StreamParser p;
    auto frames = p.push(encode(position_frame(0, 511234567, -665432100, 120500)));
    CHECK_EQ(frames.size(), 1u);
    const auto& pos = std::get<GlobalPosition>(frames[0].payload);
    CHECK_EQ(pos.lat_e7, 511234567);
    CHECK_EQ(pos.lon_e7, -665432100);
    CHECK_EQ(pos.alt_mm, 120500);

    frames = p.push(encode(Frame{1, 1, 1, Attitude{0.1f, -0.25f, 3.0f}}));
    CHECK_EQ(frames.size(), 1u);
    CHECK_NEAR(std::get<Attitude>(frames[0].payload).pitch_rad, -0.25f, 1e-6);

    frames = p.push(encode(Frame{2, 1, 1, Battery{15800, 64}}));
    CHECK_EQ(std::get<Battery>(frames[0].payload).remaining_pct, 64);

    frames = p.push(encode(Frame{3, 1, 1, Heartbeat{FlightMode::ReturnToLaunch, true}}));
    CHECK(std::get<Heartbeat>(frames[0].payload).mode == FlightMode::ReturnToLaunch);
    CHECK_EQ(p.stats().frames_ok, 4u);
}

TEST("Parser rejects a frame with a corrupted payload byte") {
    StreamParser p;
    auto bytes = encode(position_frame(0, 1, 2, 3));
    bytes[kHeaderLen + 1] ^= 0x01;  // single bit flip
    CHECK(p.push(bytes).empty());
    CHECK_EQ(p.stats().crc_errors, 1u);
}

TEST("Parser skips line noise and resynchronises on the next frame") {
    StreamParser p;
    std::vector<std::uint8_t> stream = {0x00, 0x13, 0x37, 0xAB};
    auto good = encode(Frame{0, 1, 1, Heartbeat{}});
    stream.insert(stream.end(), good.begin(), good.end());
    auto frames = p.push(stream);
    CHECK_EQ(frames.size(), 1u);
    CHECK_EQ(p.stats().bytes_discarded, 4u);
}

TEST("Parser handles frames split across arbitrary read boundaries") {
    StreamParser p;
    auto bytes = encode(position_frame(0, 10, 20, 30));
    std::size_t decoded = 0;
    for (auto b : bytes)
        if (p.push(b)) ++decoded;  // one byte at a time, like a serial port
    CHECK_EQ(decoded, 1u);
}

TEST("Sequence gaps are counted as dropped frames, including wraparound") {
    StreamParser p;
    p.push(encode(Frame{254, 1, 1, Heartbeat{}}));
    p.push(encode(Frame{1, 1, 1, Heartbeat{}}));  // 255 and 0 were lost
    CHECK_EQ(p.stats().dropped_frames, 2u);
}

TEST("Unknown message ids are counted and ignored") {
    StreamParser p;
    auto bytes = encode(Frame{0, 1, 1, Heartbeat{}});
    bytes[5] = 200;  // msg id the ground station does not know
    CHECK(p.push(bytes).empty());
    CHECK_EQ(p.stats().unknown_msgs, 1u);
}

TEST("CRC_EXTRA rejects a valid-looking frame with a mismatched message id") {
    // Attitude and GlobalPosition are both 12 bytes, so only CRC_EXTRA can tell
    // that the id was changed in transit.
    StreamParser p;
    auto bytes = encode(Frame{0, 1, 1, Attitude{}});
    bytes[5] = static_cast<std::uint8_t>(MsgId::GlobalPosition);  // same 12-byte length
    CHECK(p.push(bytes).empty());
    CHECK_EQ(p.stats().crc_errors, 1u);
}
