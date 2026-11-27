#include "geometry/polygons.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace geometry {
namespace {
long double turn(Point a, Point b, Point c) {
    return (static_cast<long double>(b.x) - a.x) * (static_cast<long double>(c.y) - a.y) -
           (static_cast<long double>(b.y) - a.y) * (static_cast<long double>(c.x) - a.x);
}
} // namespace
std::vector<Point> convexHull(std::vector<Point> points) {
    for (auto p : points)
        if (!std::isfinite(p.x) || !std::isfinite(p.y))
            throw std::invalid_argument("Нужны конечные координаты");
    std::sort(points.begin(), points.end(),
              [](Point a, Point b) { return a.x < b.x || (a.x == b.x && a.y < b.y); });
    points.erase(std::unique(points.begin(), points.end(),
                             [](Point a, Point b) { return a.x == b.x && a.y == b.y; }),
                 points.end());
    if (points.size() < 3)
        return points;
    std::vector<Point> lower, upper;
    for (auto p : points) {
        while (lower.size() > 1 && turn(lower[lower.size() - 2], lower.back(), p) <= 0)
            lower.pop_back();
        lower.push_back(p);
    }
    for (auto it = points.rbegin(); it != points.rend(); ++it) {
        while (upper.size() > 1 && turn(upper[upper.size() - 2], upper.back(), *it) <= 0)
            upper.pop_back();
        upper.push_back(*it);
    }
    lower.pop_back();
    upper.pop_back();
    lower.insert(lower.end(), upper.begin(), upper.end());
    return lower;
}
double polygonArea(const std::vector<Point> &p) {
    if (p.size() < 3)
        return 0;
    long double sum = 0;
    for (size_t i = 1; i + 1 < p.size(); ++i)
        sum += turn(p[0], p[i], p[i + 1]);
    return static_cast<double>(std::abs(sum) / 2);
}
double polygonPerimeter(const std::vector<Point> &p) {
    if (p.size() < 2)
        return 0;
    double sum = 0;
    for (size_t i = 0; i < p.size(); ++i)
        sum += distance(p[i], p[(i + 1) % p.size()]);
    return sum;
}
} // namespace geometry
