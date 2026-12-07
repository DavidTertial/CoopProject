#include "gcs/codec.hpp"

#include <cstring>
#include <type_traits>

#include "gcs/crc.hpp"

namespace gcs {
namespace {

// Little-endian helpers so the byte layout is identical on every platform.
void put_u16(std::vector<std::uint8_t>& out, std::uint16_t v) {
    out.push_back(static_cast<std::uint8_t>(v & 0xFF));
    out.push_back(static_cast<std::uint8_t>(v >> 8));
}
void put_u32(std::vector<std::uint8_t>& out, std::uint32_t v) {
    for (int i = 0; i < 4; ++i) out.push_back(static_cast<std::uint8_t>(v >> (8 * i)));
}
void put_i32(std::vector<std::uint8_t>& out, std::int32_t v) { put_u32(out, static_cast<std::uint32_t>(v)); }
void put_f32(std::vector<std::uint8_t>& out, float f) {
    std::uint32_t bits;
    std::memcpy(&bits, &f, sizeof bits);
    put_u32(out, bits);
}
std::uint16_t get_u16(const std::uint8_t* p) { return static_cast<std::uint16_t>(p[0] | (p[1] << 8)); }
std::uint32_t get_u32(const std::uint8_t* p) {
    return static_cast<std::uint32_t>(p[0]) | (static_cast<std::uint32_t>(p[1]) << 8) |
           (static_cast<std::uint32_t>(p[2]) << 16) | (static_cast<std::uint32_t>(p[3]) << 24);
}
std::int32_t get_i32(const std::uint8_t* p) { return static_cast<std::int32_t>(get_u32(p)); }
float get_f32(const std::uint8_t* p) {
    std::uint32_t bits = get_u32(p);
    float f;
    std::memcpy(&f, &bits, sizeof f);
    return f;
}

MsgId id_of(const Payload& p) {
    return std::visit(
        [](const auto& m) -> MsgId {
            using T = std::decay_t<decltype(m)>;
            if constexpr (std::is_same_v<T, Heartbeat>) return MsgId::Heartbeat;
            else if constexpr (std::is_same_v<T, Battery>) return MsgId::Battery;
            else if constexpr (std::is_same_v<T, Attitude>) return MsgId::Attitude;
            else return MsgId::GlobalPosition;
        },
        p);
}

void encode_payload(const Payload& p, std::vector<std::uint8_t>& out) {
    std::visit(
        [&out](const auto& m) {
            using T = std::decay_t<decltype(m)>;
            if constexpr (std::is_same_v<T, Heartbeat>) {
                out.push_back(static_cast<std::uint8_t>(m.mode));
                out.push_back(m.armed ? 1 : 0);
            } else if constexpr (std::is_same_v<T, Battery>) {
                put_u16(out, m.voltage_mv);
                out.push_back(static_cast<std::uint8_t>(m.remaining_pct));
            } else if constexpr (std::is_same_v<T, Attitude>) {
                put_f32(out, m.roll_rad);
                put_f32(out, m.pitch_rad);
                put_f32(out, m.yaw_rad);
            } else {
                put_i32(out, m.lat_e7);
                put_i32(out, m.lon_e7);
                put_i32(out, m.alt_mm);
            }
        },
        p);
}

}  // namespace

std::optional<std::uint8_t> crc_extra(std::uint8_t msg_id) {
    switch (static_cast<MsgId>(msg_id)) {
        case MsgId::Heartbeat: return 50;
        case MsgId::Battery: return 124;
        case MsgId::Attitude: return 39;
        case MsgId::GlobalPosition: return 104;
    }
    return std::nullopt;
}

std::optional<std::uint8_t> payload_length(std::uint8_t msg_id) {
    switch (static_cast<MsgId>(msg_id)) {
        case MsgId::Heartbeat: return 2;
        case MsgId::Battery: return 3;
        case MsgId::Attitude: return 12;
        case MsgId::GlobalPosition: return 12;
    }
    return std::nullopt;
}

std::vector<std::uint8_t> encode(const Frame& frame) {
    std::vector<std::uint8_t> payload;
    encode_payload(frame.payload, payload);
    const auto msg_id = static_cast<std::uint8_t>(id_of(frame.payload));

    std::vector<std::uint8_t> out;
    out.reserve(kHeaderLen + payload.size() + kCrcLen);
    out.push_back(kStartByte);
    out.push_back(static_cast<std::uint8_t>(payload.size()));
    out.push_back(frame.seq);
    out.push_back(frame.system_id);
    out.push_back(frame.component_id);
    out.push_back(msg_id);
    out.insert(out.end(), payload.begin(), payload.end());

    Crc16 crc;
    crc.accumulate(out.data() + 1, out.size() - 1);  // start byte is excluded
    crc.accumulate(*crc_extra(msg_id));
    put_u16(out, crc.value());
    return out;
}

std::optional<Payload> decode_payload(std::uint8_t msg_id, const std::uint8_t* d, std::size_t len) {
    auto expected = payload_length(msg_id);
    if (!expected || *expected != len) return std::nullopt;

    switch (static_cast<MsgId>(msg_id)) {
        case MsgId::Heartbeat:
            if (d[0] > static_cast<std::uint8_t>(FlightMode::ReturnToLaunch)) return std::nullopt;
            return Heartbeat{static_cast<FlightMode>(d[0]), d[1] != 0};
        case MsgId::Battery:
            return Battery{get_u16(d), static_cast<std::int8_t>(d[2])};
        case MsgId::Attitude:
            return Attitude{get_f32(d), get_f32(d + 4), get_f32(d + 8)};
        case MsgId::GlobalPosition:
            return GlobalPosition{get_i32(d), get_i32(d + 4), get_i32(d + 8)};
    }
    return std::nullopt;
}

}  // namespace gcs
