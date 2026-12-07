#include "gcs/vehicle_state.hpp"

#include <type_traits>

namespace gcs {

void VehicleState::apply(const Frame& frame, Millis now) {
    std::visit(
        [&](const auto& m) {
            using T = std::decay_t<decltype(m)>;
            if constexpr (std::is_same_v<T, Heartbeat>) {
                mode_ = m.mode;
                armed_ = m.armed;
                last_heartbeat_ = now;
            } else if constexpr (std::is_same_v<T, Battery>) {
                battery_pct_ = m.remaining_pct;
            } else if constexpr (std::is_same_v<T, Attitude>) {
                attitude_ = m;
            } else {
                pos_ = m;
                alt_mm_ = m.alt_mm;
            }
        },
        frame.payload);
}

bool VehicleState::link_alive(Millis now, Millis timeout) const {
    return last_heartbeat_ && now - *last_heartbeat_ <= timeout;
}

std::optional<LatLon> VehicleState::position() const {
    if (!pos_) return std::nullopt;
    return LatLon{pos_->lat_e7 / 1e7, pos_->lon_e7 / 1e7};
}

std::optional<int> VehicleState::battery_pct() const {
    if (battery_pct_ < 0) return std::nullopt;
    return battery_pct_;
}

}  // namespace gcs
