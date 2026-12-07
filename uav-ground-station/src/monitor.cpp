#include "gcs/monitor.hpp"

namespace gcs {

const char* to_string(AlertType t) {
    switch (t) {
        case AlertType::GeofenceBreach: return "GEOFENCE_BREACH";
        case AlertType::GeofenceReturn: return "GEOFENCE_RETURN";
        case AlertType::LowBattery: return "LOW_BATTERY";
        case AlertType::LinkLost: return "LINK_LOST";
        case AlertType::LinkRestored: return "LINK_RESTORED";
    }
    return "UNKNOWN";
}

SafetyMonitor::SafetyMonitor(std::shared_ptr<const Geofence> fence, int low_battery_pct, Millis link_timeout)
    : fence_(std::move(fence)), low_battery_pct_(low_battery_pct), link_timeout_(link_timeout) {}

void SafetyMonitor::publish(AlertType t, Millis now, std::string msg) {
    const Alert a{t, now, std::move(msg)};
    for (const auto& l : listeners_) l(a);
}

void SafetyMonitor::evaluate(const VehicleState& v, Millis now) {
    const bool alive = v.link_alive(now, link_timeout_);
    if (alive) ever_linked_ = true;
    if (ever_linked_ && !alive && !link_lost_) {
        link_lost_ = true;
        publish(AlertType::LinkLost, now, "No heartbeat within timeout");
    } else if (alive && link_lost_) {
        link_lost_ = false;
        publish(AlertType::LinkRestored, now, "Heartbeat resumed");
    }

    if (auto pos = v.position(); pos && fence_) {
        const bool outside = !fence_->contains(*pos);
        if (outside && !outside_fence_) publish(AlertType::GeofenceBreach, now, "Vehicle left geofence");
        if (!outside && outside_fence_) publish(AlertType::GeofenceReturn, now, "Vehicle back inside geofence");
        outside_fence_ = outside;
    }

    if (auto pct = v.battery_pct()) {
        const bool low = *pct <= low_battery_pct_;
        if (low && !battery_low_)
            publish(AlertType::LowBattery, now, "Battery at " + std::to_string(*pct) + "%");
        battery_low_ = low;
    }
}

}  // namespace gcs
