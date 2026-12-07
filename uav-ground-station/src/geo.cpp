#include "gcs/geo.hpp"

#include <cmath>

namespace gcs {
namespace {
constexpr double kEarthRadiusM = 6371008.8;
constexpr double kPi = 3.14159265358979323846;
double rad(double deg) { return deg * kPi / 180.0; }
}  // namespace

double distance_m(const LatLon& a, const LatLon& b) {
    const double dlat = rad(b.lat_deg - a.lat_deg);
    const double dlon = rad(b.lon_deg - a.lon_deg);
    const double h = std::sin(dlat / 2) * std::sin(dlat / 2) +
                     std::cos(rad(a.lat_deg)) * std::cos(rad(b.lat_deg)) * std::sin(dlon / 2) * std::sin(dlon / 2);
    return 2 * kEarthRadiusM * std::asin(std::sqrt(h));
}

bool CircularGeofence::contains(const LatLon& p) const { return distance_m(centre_, p) <= radius_m_; }

bool PolygonGeofence::contains(const LatLon& p) const {
    if (v_.size() < 3) return false;
    bool inside = false;
    for (std::size_t i = 0, j = v_.size() - 1; i < v_.size(); j = i++) {
        const auto& a = v_[i];
        const auto& b = v_[j];
        const bool crosses = (a.lat_deg > p.lat_deg) != (b.lat_deg > p.lat_deg);
        if (crosses) {
            const double lon_at = (b.lon_deg - a.lon_deg) * (p.lat_deg - a.lat_deg) / (b.lat_deg - a.lat_deg) + a.lon_deg;
            if (p.lon_deg < lon_at) inside = !inside;
        }
    }
    return inside;
}

}  // namespace gcs
