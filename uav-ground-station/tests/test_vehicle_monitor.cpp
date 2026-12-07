#include <memory>
#include <vector>

#include "gcs/monitor.hpp"
#include "gcs/vehicle_state.hpp"
#include "test_framework.hpp"

using namespace gcs;

namespace {
Frame pos(double lat, double lon) {
    return Frame{0, 1, 1, GlobalPosition{static_cast<std::int32_t>(lat * 1e7), static_cast<std::int32_t>(lon * 1e7), 50000}};
}
Frame hb() { return Frame{0, 1, 1, Heartbeat{FlightMode::Auto, true}}; }

struct Harness {
    VehicleState v;
    SafetyMonitor m{std::make_shared<CircularGeofence>(LatLon{51.0, -114.0}, 500.0), 20, 3000};
    std::vector<AlertType> alerts;
    Harness() {
        m.subscribe([this](const Alert& a) { alerts.push_back(a.type); });
    }
};
}  // namespace

TEST("Vehicle state reflects the latest heartbeat, position and battery") {
    VehicleState v;
    v.apply(hb(), 0);
    v.apply(pos(51.0, -114.0), 10);
    v.apply(Frame{0, 1, 1, Battery{15000, 55}}, 20);
    CHECK(v.armed());
    CHECK(v.mode() == FlightMode::Auto);
    CHECK_NEAR(v.position()->lat_deg, 51.0, 1e-7);
    CHECK_NEAR(v.altitude_m(), 50.0, 1e-9);
    CHECK_EQ(*v.battery_pct(), 55);
}

TEST("Unknown battery level is reported as absent, not zero") {
    VehicleState v;
    v.apply(Frame{0, 1, 1, Battery{15000, -1}}, 0);
    CHECK(!v.battery_pct().has_value());
}

TEST("Geofence breach fires once, then return fires once") {
    Harness h;
    h.v.apply(hb(), 0);
    h.v.apply(pos(51.0, -114.0), 0);
    h.m.evaluate(h.v, 0);
    h.v.apply(pos(51.01, -114.0), 100);  // ~1.1 km out
    h.m.evaluate(h.v, 100);
    h.m.evaluate(h.v, 200);  // still outside: no duplicate alert
    h.v.apply(pos(51.0, -114.0), 300);
    h.m.evaluate(h.v, 300);
    CHECK_EQ(h.alerts.size(), 2u);
    CHECK(h.alerts[0] == AlertType::GeofenceBreach);
    CHECK(h.alerts[1] == AlertType::GeofenceReturn);
}

TEST("Link loss fires after heartbeat timeout and clears when it resumes") {
    Harness h;
    h.v.apply(hb(), 0);
    h.m.evaluate(h.v, 1000);
    h.m.evaluate(h.v, 3500);  // 3.5 s since last heartbeat
    h.v.apply(hb(), 4000);
    h.m.evaluate(h.v, 4000);
    CHECK_EQ(h.alerts.size(), 2u);
    CHECK(h.alerts[0] == AlertType::LinkLost);
    CHECK(h.alerts[1] == AlertType::LinkRestored);
}

TEST("No link-lost alert before the first heartbeat is ever received") {
    Harness h;
    h.m.evaluate(h.v, 10000);
    CHECK(h.alerts.empty());
}

TEST("Low battery fires once at the threshold") {
    Harness h;
    h.v.apply(Frame{0, 1, 1, Battery{15000, 21}}, 0);
    h.m.evaluate(h.v, 0);
    h.v.apply(Frame{0, 1, 1, Battery{14000, 20}}, 100);
    h.m.evaluate(h.v, 100);
    h.v.apply(Frame{0, 1, 1, Battery{13900, 18}}, 200);
    h.m.evaluate(h.v, 200);
    CHECK_EQ(h.alerts.size(), 1u);
    CHECK(h.alerts[0] == AlertType::LowBattery);
}
