# UAV Ground Station Telemetry Core (C++17)

A small ground control station core for an uncrewed aerial vehicle. It decodes a
MAVLink-style telemetry stream over a noisy radio link, tracks vehicle state,
and raises safety alerts (geofence breach, link loss, low battery).

Built test-first: each behaviour below has a unit test that was written before
the code that makes it pass.

## What it does

- **Binary protocol codec**: MAVLink v1-style framing (start byte, length,
  sequence, system/component id, message id, payload, CRC-16). Includes
  MAVLink's CRC_EXTRA seed so a frame with the wrong layout is rejected even if
  its checksum bytes look valid. Little-endian encoding so the wire format is
  the same on every platform.
- **Streaming parser**: byte-at-a-time state machine that survives line noise,
  bit flips and frames split across reads, and resynchronises on the next start
  byte. Tracks link quality: good frames, CRC errors, unknown messages, and
  dropped frames inferred from sequence gaps (with 8-bit wraparound).
- **Vehicle state**: flight mode, armed state, position, altitude, attitude and
  battery built up from decoded messages; heartbeat-based link health.
- **Geofencing**: haversine distance, circular fences, and polygon fences
  (ray casting, works for concave shapes).
- **Safety monitor (Observer pattern)**: subscribers receive edge-triggered
  alerts, so each condition fires once when it starts and once when it clears.
- **Simulator**: a 60-second flight that overshoots the geofence, loses link for
  5 seconds, and returns to launch on a lossy, noisy link.

Message payloads are simplified and are not wire-compatible with a real autopilot.

## Requirements

System requirements and a traceability matrix linking each one to its
verification test are in [REQUIREMENTS.md](REQUIREMENTS.md).

## Build and run

Requires CMake 3.16+ and a C++17 compiler (GCC, Clang or MSVC). No other dependencies.

```
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure   # 22 unit tests
./build/ground_station                         # simulated flight
```

CI builds and tests on Linux, Windows and macOS through GitHub Actions.

## Layout

```
include/gcs/   public headers (codec, parser, geo, vehicle_state, monitor)
src/           implementation
tests/         unit tests + a minimal dependency-free test harness
app/           simulated ground station session
```
