#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "gcs/geo.hpp"
#include "gcs/vehicle_state.hpp"

namespace gcs {

enum class AlertType { GeofenceBreach, GeofenceReturn, LowBattery, LinkLost, LinkRestored };

struct Alert {
    AlertType type;
    Millis time;
    std::string message;
};

const char* to_string(AlertType t);

// Watches vehicle state and publishes alerts to subscribers (Observer pattern).
// Alerts are edge-triggered: each condition fires once when it starts and once
// when it clears, so operators are not flooded every telemetry tick.
class SafetyMonitor {
public:
    using Listener = std::function<void(const Alert&)>;

    SafetyMonitor(std::shared_ptr<const Geofence> fence, int low_battery_pct = 20, Millis link_timeout = 3000);

    void subscribe(Listener l) { listeners_.push_back(std::move(l)); }
    void evaluate(const VehicleState& v, Millis now);

private:
    void publish(AlertType t, Millis now, std::string msg);

    std::shared_ptr<const Geofence> fence_;
    int low_battery_pct_;
    Millis link_timeout_;
    std::vector<Listener> listeners_;

    bool outside_fence_ = false;
    bool battery_low_ = false;
    bool link_lost_ = false;
    bool ever_linked_ = false;
};

}  // namespace gcs
