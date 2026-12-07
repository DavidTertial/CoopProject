#pragma once
#include <cstdint>
#include <variant>

namespace gcs {

// Simplified MAVLink-style messages. Layouts are inspired by MAVLink v1 but are
// not wire-compatible with real autopilots.
enum class MsgId : std::uint8_t {
    Heartbeat = 0,
    Battery = 1,
    Attitude = 30,
    GlobalPosition = 33,
};

enum class FlightMode : std::uint8_t { Manual = 0, Loiter = 1, Auto = 2, ReturnToLaunch = 3 };

struct Heartbeat {
    FlightMode mode = FlightMode::Manual;
    bool armed = false;
};

struct Battery {
    std::uint16_t voltage_mv = 0;
    std::int8_t remaining_pct = -1;  // -1 = unknown
};

struct Attitude {
    float roll_rad = 0, pitch_rad = 0, yaw_rad = 0;
};

struct GlobalPosition {
    std::int32_t lat_e7 = 0;  // degrees * 1e7
    std::int32_t lon_e7 = 0;
    std::int32_t alt_mm = 0;  // above home
};

using Payload = std::variant<Heartbeat, Battery, Attitude, GlobalPosition>;

struct Frame {
    std::uint8_t seq = 0;
    std::uint8_t system_id = 1;
    std::uint8_t component_id = 1;
    Payload payload;
};

}  // namespace gcs
