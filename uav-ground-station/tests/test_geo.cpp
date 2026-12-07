#include "gcs/geo.hpp"
#include "test_framework.hpp"

using namespace gcs;

TEST("One degree of latitude is about 111.19 km") {
    // Arc length = R * pi / 180 with the mean Earth radius 6371.0088 km.
    CHECK_NEAR(distance_m({51.0, -114.0}, {52.0, -114.0}) / 1000.0, 111.195, 0.01);
}

TEST("Longitude distance shrinks with latitude (cos factor)") {
    const double at_equator = distance_m({0.0, 0.0}, {0.0, 1.0});
    const double at_60n = distance_m({60.0, 0.0}, {60.0, 1.0});
    CHECK_NEAR(at_60n / at_equator, 0.5, 0.001);
}

TEST("Distance from a point to itself is zero") {
    const LatLon p{51.0, -114.0};
    CHECK_NEAR(distance_m(p, p), 0.0, 1e-9);
}

TEST("Circular geofence includes the boundary and excludes points beyond it") {
    const LatLon home{51.0, -114.0};
    CircularGeofence fence(home, 500.0);
    CHECK(fence.contains(home));
    CHECK(fence.contains({51.0040, -114.0}));   // ~445 m north
    CHECK(!fence.contains({51.0050, -114.0}));  // ~556 m north
}

TEST("Polygon geofence handles a concave (L-shaped) boundary") {
    // L shape: the top-right quadrant is outside.
    PolygonGeofence fence({{0, 0}, {0, 2}, {1, 2}, {1, 1}, {2, 1}, {2, 0}});
    CHECK(fence.contains({0.5, 0.5}));
    CHECK(fence.contains({0.5, 1.5}));
    CHECK(fence.contains({1.5, 0.5}));
    CHECK(!fence.contains({1.5, 1.5}));
    CHECK(!fence.contains({3.0, 3.0}));
}

TEST("Degenerate polygon contains nothing") {
    PolygonGeofence fence({{0, 0}, {1, 1}});
    CHECK(!fence.contains({0.5, 0.5}));
}
