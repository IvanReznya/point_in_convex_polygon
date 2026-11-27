#include "geometry/point_classification.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace geometry {
namespace {
long double turn(Point a, Point b, Point p) {
    return (static_cast<long double>(b.x) - a.x) * (static_cast<long double>(p.y) - a.y) -
           (static_cast<long double>(b.y) - a.y) * (static_cast<long double>(p.x) - a.x);
}
long double distanceToSegment(Point p, Point a, Point b) {
    long double dx = static_cast<long double>(b.x) - a.x, dy = static_cast<long double>(b.y) - a.y;
    long double px = static_cast<long double>(p.x) - a.x, py = static_cast<long double>(p.y) - a.y;
    long double lengthSquared = dx * dx + dy * dy;
    if (lengthSquared == 0)
        return std::hypot(px, py);
    long double t = std::clamp((px * dx + py * dy) / lengthSquared, 0.L, 1.L);
    return std::hypot(px - t * dx, py - t * dy);
}
} // namespace
PointLocation locateInConvexPolygon(const std::vector<Point> &polygon, Point point,
                                    double tolerance) {
    if (!std::isfinite(tolerance) || tolerance < 0 || !std::isfinite(point.x) ||
        !std::isfinite(point.y))
        throw std::invalid_argument("Нужны конечная точка и неотрицательный допуск");
    for (auto p : polygon)
        if (!std::isfinite(p.x) || !std::isfinite(p.y))
            throw std::invalid_argument("Неконечная координата вершины");
    if (polygon.empty())
        return PointLocation::Outside;
    // Проверяем расстояние до отрезка, включая его концы. Продолжение ребра не граница.
    for (size_t i = 0; i < polygon.size(); ++i)
        if (distanceToSegment(point, polygon[i], polygon[(i + 1) % polygon.size()]) <= tolerance)
            return PointLocation::Boundary;
    if (polygon.size() < 3)
        return PointLocation::Outside;
    bool positive = false, negative = false, hasArea = false;
    for (size_t i = 0; i < polygon.size(); ++i) {
        auto a = polygon[i], b = polygon[(i + 1) % polygon.size()];
        long double side = turn(a, b, point);
        positive = positive || side > 0;
        negative = negative || side < 0;
        if (positive && negative)
            return PointLocation::Outside;
        if (turn(polygon[0], a, b) != 0)
            hasArea = true;
    }
    // У выпуклого невырожденного многоугольника внутренние точки с одной стороны всех рёбер.
    return hasArea ? PointLocation::Inside : PointLocation::Outside;
}
} // namespace geometry
