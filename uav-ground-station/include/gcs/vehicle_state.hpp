#pragma once
#include <cstdint>
#include <optional>

#include "gcs/geo.hpp"
#include "gcs/messages.hpp"

namespace gcs {

using Millis = std::uint64_t;

// Latest known state of one vehicle, built up from decoded frames.
class VehicleState {
public:
    void apply(const Frame& frame, Millis now);

    bool link_alive(Millis now, Millis timeout = 3000) const;
    std::optional<LatLon> position() const;

    FlightMode mode() const { return mode_; }
    bool armed() const { return armed_; }
    double altitude_m() const { return alt_mm_ / 1000.0; }
    std::optional<int> battery_pct() const;
    const Attitude& attitude() const { return attitude_; }

private:
    FlightMode mode_ = FlightMode::Manual;
    bool armed_ = false;
    std::optional<GlobalPosition> pos_;
    std::int32_t alt_mm_ = 0;
    std::int8_t battery_pct_ = -1;
    Attitude attitude_;
    std::optional<Millis> last_heartbeat_;
};

}  // namespace gcs
