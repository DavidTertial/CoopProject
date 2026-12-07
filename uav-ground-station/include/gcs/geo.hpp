#pragma once
#include <vector>

namespace gcs {

struct LatLon {
    double lat_deg = 0;
    double lon_deg = 0;
};

// Great-circle distance in metres (haversine, mean Earth radius).
double distance_m(const LatLon& a, const LatLon& b);

class Geofence {
public:
    virtual ~Geofence() = default;
    virtual bool contains(const LatLon& p) const = 0;
};

class CircularGeofence : public Geofence {
public:
    CircularGeofence(LatLon centre, double radius_m) : centre_(centre), radius_m_(radius_m) {}
    bool contains(const LatLon& p) const override;

private:
    LatLon centre_;
    double radius_m_;
};

// Even-odd ray casting; fine for the small fences a ground station draws.
class PolygonGeofence : public Geofence {
public:
    explicit PolygonGeofence(std::vector<LatLon> vertices) : v_(std::move(vertices)) {}
    bool contains(const LatLon& p) const override;

private:
    std::vector<LatLon> v_;
};

}  // namespace gcs
