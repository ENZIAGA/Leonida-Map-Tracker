#pragma once
// A tour: the stops nearest to the player, in an order without needless back and forth. The idea and the
// method (always the next nearest, then every stretch that is shorter the other way round is turned) come from
// CompletionistVI (github.com/bigFloofster/completionistVI, MIT), written again here. While the tour runs,
// InputController::goToTourStop still goes to the nearest stop left from where the player is.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace lmap {

struct TourPoint {
    double x = 0.0;
    double y = 0.0;
    int id = -1;  // the caller's own: what the stop is
};

// Length of the path from (sx, sy) through the points in this order.
inline double tourLength(const std::vector<TourPoint>& stops, double sx, double sy) {
    double n = 0.0, x = sx, y = sy;
    for (const auto& p : stops) {
        n += std::hypot(p.x - x, p.y - y);
        x = p.x;
        y = p.y;
    }
    return n;
}

// The maxStops points nearest to (sx, sy), ordered for the shortest walk found. Ties go by id, so the same
// points always give the same tour.
inline std::vector<TourPoint> planTour(std::vector<TourPoint> pts, double sx, double sy, size_t maxStops) {
    const auto dist = [&](const TourPoint& p) { return std::hypot(p.x - sx, p.y - sy); };
    std::sort(pts.begin(), pts.end(), [&](const TourPoint& a, const TourPoint& b) {
        const double da = dist(a), db = dist(b);
        return da != db ? da < db : a.id < b.id;
    });
    if (pts.size() > maxStops) pts.resize(maxStops);

    std::vector<TourPoint> stops;
    stops.reserve(pts.size());
    double x = sx, y = sy;
    while (!pts.empty()) {
        size_t best = 0;
        double bestD = 0.0;
        for (size_t i = 0; i < pts.size(); ++i) {
            const double d = std::hypot(pts[i].x - x, pts[i].y - y);
            if (i == 0 || d < bestD || (d == bestD && pts[i].id < pts[best].id)) {
                best = i;
                bestD = d;
            }
        }
        stops.push_back(pts[best]);
        x = pts[best].x;
        y = pts[best].y;
        pts.erase(pts.begin() + static_cast<std::ptrdiff_t>(best));
    }

    // 2-opt on an open path: turn round any stretch that makes the walk shorter, until none does
    for (int round = 0; round < 50; ++round) {
        bool better = false;
        for (size_t i = 0; i + 1 < stops.size(); ++i) {
            for (size_t j = i + 1; j < stops.size(); ++j) {
                std::vector<TourPoint> tried = stops;
                std::reverse(tried.begin() + static_cast<std::ptrdiff_t>(i), tried.begin() + static_cast<std::ptrdiff_t>(j) + 1);
                if (tourLength(tried, sx, sy) < tourLength(stops, sx, sy) - 1.0) {
                    stops = std::move(tried);
                    better = true;
                }
            }
        }
        if (!better) break;
    }
    return stops;
}

}  // namespace lmap
