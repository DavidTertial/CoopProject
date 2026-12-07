# System Requirements and Verification Traceability

Requirements for the ground station telemetry core, each traced to the test or
demonstration that verifies it. Verification methods: **T** = automated test,
**D** = demonstration (simulated flight in `app/main.cpp`), **I** = inspection.

## Mission scenario

An operator monitors one UAV over a lossy radio link. The ground station must
show accurate vehicle state and warn the operator when the vehicle leaves its
operating area, loses contact, or runs low on battery.

## Requirements

| ID | Requirement | Method | Verified by |
|----|-------------|--------|-------------|
| SR-01 | The ground station shall decode every supported message type to the values that were transmitted. | T | Round trip: every message type decodes to what was encoded |
| SR-02 | The ground station shall reject any frame with a corrupted byte. | T | Parser rejects a frame with a corrupted payload byte |
| SR-03 | The ground station shall reject a frame whose message id was altered in transit, even if payload lengths match. | T | CRC_EXTRA rejects a valid-looking frame with a mismatched message id |
| SR-04 | The checksum shall implement CRC-16/MCRF4XX. | T | CRC-16/MCRF4XX matches the published check value; CRC reset returns to the initial seed |
| SR-05 | The ground station shall discard line noise and resume decoding at the next valid frame. | T | Parser skips line noise and resynchronises on the next frame |
| SR-06 | The ground station shall decode frames delivered one byte at a time or split across reads. | T | Parser handles frames split across arbitrary read boundaries |
| SR-07 | The ground station shall count dropped frames from sequence gaps, including 8-bit wraparound. | T | Sequence gaps are counted as dropped frames, including wraparound |
| SR-08 | The ground station shall ignore and count unknown message types without failing. | T | Unknown message ids are counted and ignored |
| SR-09 | Vehicle state shall reflect the most recent mode, armed state, position, altitude and battery. | T | Vehicle state reflects the latest heartbeat, position and battery |
| SR-10 | An unknown battery level shall be reported as unavailable, not as 0%. | T | Unknown battery level is reported as absent, not zero |
| SR-11 | Distance calculations shall be accurate to within 10 m per degree of latitude and account for longitude convergence. | T | One degree of latitude is about 111.19 km; Longitude distance shrinks with latitude |
| SR-12 | The operator shall be able to define circular and polygon (including concave) geofences; a point on a circular boundary counts as inside. | T | Circular geofence includes the boundary...; Polygon geofence handles a concave boundary; Degenerate polygon contains nothing |
| SR-13 | The ground station shall alert once when the vehicle leaves the geofence and once when it returns. | T, D | Geofence breach fires once, then return fires once; simulated flight t=22 s and t=37 s |
| SR-14 | The ground station shall alert once when no heartbeat is received for 3 s, and once when it resumes; no alert before first contact. | T, D | Link loss fires after heartbeat timeout...; No link-lost alert before the first heartbeat; simulated 5 s blackout |
| SR-15 | The ground station shall alert once when battery reaches the low threshold. | T, D | Low battery fires once at the threshold; simulated flight |
| SR-16 | The software shall build and pass all tests on Linux, Windows and macOS. | T | GitHub Actions matrix (Linux verified locally with GCC and Clang) |
| SR-17 | The software shall build with no compiler warnings at high warning levels. | I | `-Wall -Wextra -Wpedantic` with `-Werror` on Clang |

## End-to-end scenario (demonstration)

`./build/ground_station` runs a 60 s flight over a link with random noise,
bit flips and 3% frame loss: outbound in AUTO, past the 400 m geofence,
return to launch, a 5 s radio blackout, and battery falling below 25%.
Expected alerts, in order: GEOFENCE_BREACH, GEOFENCE_RETURN, LINK_LOST,
LINK_RESTORED, LOW_BATTERY.
