// Simulated ground control session: a vehicle flies a short mission over a
// noisy radio link, and the ground station decodes telemetry and raises alerts.
#include <cmath>
#include <cstdio>
#include <memory>
#include <random>

#include "gcs/codec.hpp"
#include "gcs/monitor.hpp"
#include "gcs/parser.hpp"
#include "gcs/vehicle_state.hpp"

using namespace gcs;

namespace {

const char* mode_name(FlightMode m) {
    switch (m) {
        case FlightMode::Manual: return "MANUAL";
        case FlightMode::Loiter: return "LOITER";
        case FlightMode::Auto: return "AUTO";
        case FlightMode::ReturnToLaunch: return "RTL";
    }
    return "?";
}

// Simple radio model: random noise bytes, occasional bit flips, dropped frames,
// and a scripted blackout window to exercise link-loss detection.
struct NoisyLink {
    std::mt19937 rng{42};
    std::uniform_real_distribution<double> u{0.0, 1.0};

    std::vector<std::uint8_t> transmit(std::vector<std::uint8_t> frame, bool blackout) {
        std::vector<std::uint8_t> out;
        if (blackout || u(rng) < 0.03) return out;  // frame lost
        if (u(rng) < 0.05) out.push_back(static_cast<std::uint8_t>(rng()));  // noise
        if (u(rng) < 0.04) frame[rng() % frame.size()] ^= 0x10;             // bit flip
        out.insert(out.end(), frame.begin(), frame.end());
        return out;
    }
};

}  // namespace

int main() {
    const LatLon home{51.0447, -114.0719};  // Calgary
    auto fence = std::make_shared<CircularGeofence>(home, 400.0);

    StreamParser parser;
    VehicleState vehicle;
    SafetyMonitor monitor(fence, 25, 3000);
    monitor.subscribe([](const Alert& a) {
        std::printf("  !! t=%5.1fs  %-16s %s\n", a.time / 1000.0, to_string(a.type), a.message.c_str());
    });

    NoisyLink link;
    std::uint8_t seq = 0;
    int battery = 100;

    std::printf("Ground station: tracking vehicle 1, geofence 400 m around home\n\n");

    for (Millis t = 0; t <= 60000; t += 250) {
        // Vehicle side: fly an outbound leg that overshoots the fence, then RTL.
        const double s = t / 1000.0;
        const double out_m = s < 30 ? s * 18.0 : std::max(0.0, 540.0 - (s - 30) * 20.0);
        const double heading = 0.6;
        const double lat = home.lat_deg + (out_m * std::cos(heading)) / 111320.0;
        const double lon = home.lon_deg + (out_m * std::sin(heading)) / (111320.0 * std::cos(home.lat_deg * 3.14159265 / 180));
        const FlightMode mode = s < 30 ? FlightMode::Auto : FlightMode::ReturnToLaunch;
        if (t % 2000 == 0 && battery > 0) battery -= 3;

        std::vector<Frame> tx;
        if (t % 1000 == 0) tx.push_back({seq++, 1, 1, Heartbeat{mode, true}});
        tx.push_back({seq++, 1, 1, GlobalPosition{static_cast<std::int32_t>(lat * 1e7), static_cast<std::int32_t>(lon * 1e7), 80000}});
        tx.push_back({seq++, 1, 1, Attitude{0.02f, -0.05f, static_cast<float>(heading)}});
        if (t % 2000 == 0) tx.push_back({seq++, 1, 1, Battery{static_cast<std::uint16_t>(12600 + battery * 42), static_cast<std::int8_t>(battery)}});

        const bool blackout = s >= 40 && s < 45;
        for (const auto& f : tx)
            for (const auto& rx : parser.push(link.transmit(encode(f), blackout))) vehicle.apply(rx, t);

        monitor.evaluate(vehicle, t);

        if (t % 5000 == 0) {
            auto p = vehicle.position();
            std::printf("t=%5.1fs  %-6s  dist=%6.1f m  alt=%5.1f m  batt=%3d%%  link=%s\n", s, mode_name(vehicle.mode()),
                        p ? distance_m(home, *p) : 0.0, vehicle.altitude_m(), vehicle.battery_pct().value_or(-1),
                        vehicle.link_alive(t) ? "OK" : "LOST");
        }
    }

    const auto& st = parser.stats();
    std::printf("\nLink stats: %u frames ok, %u CRC errors, %u dropped (seq gaps), %u noise bytes discarded\n",
                st.frames_ok, st.crc_errors, st.dropped_frames, st.bytes_discarded);
    return 0;
}
