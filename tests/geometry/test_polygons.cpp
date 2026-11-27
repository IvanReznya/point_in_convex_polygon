#include "check.h"
#include "geometry/polygons.h"
#include <algorithm>
#include <limits>
#include <random>
using namespace geometry;
int main() {
    check(convexHull({}).empty(), "empty hull");
    check(convexHull({{1, 2}, {1, 2}}).size() == 1, "duplicate point");
    auto line = convexHull({{0, 0}, {1, 1}, {2, 2}, {1, 1}});
    check(line.size() == 2 && line.front().x == 0 && line.back().x == 2, "collinear extremes");
    auto h = convexHull({{0, 0}, {2, 0}, {2, 2}, {0, 2}, {1, 1}, {0, 1}, {2, 0}});
    check(h.size() == 4, "interior and duplicate removed");
    check(polygonArea(h) == 4 && polygonPerimeter(h) == 8, "square metrics");
    check(polygonArea({{0, 0}, {2, 0}, {1, 1}, {2, 2}, {0, 2}}) == 3, "concave area");
    check(polygonArea({{1e12, 1e12}, {1e12 + 2, 1e12}, {1e12 + 2, 1e12 + 2}, {1e12, 1e12 + 2}}) ==
              4,
          "translated area");

    std::mt19937 random(42);
    std::uniform_int_distribution<int> value(-500, 500);
    for (int run = 0; run < 50; ++run) {
        std::vector<Point> points;
        for (int i = 0; i < 40; ++i)
            points.push_back({double(value(random)), double(value(random))});
        auto hull = convexHull(points);
        check(hull.size() >= 3, "random nondegenerate hull");
        for (size_t i = 0; i < hull.size(); ++i) {
            auto a = hull[i], b = hull[(i + 1) % hull.size()];
            for (auto p : points) {
                long double cross =
                    (static_cast<long double>(b.x) - a.x) * (static_cast<long double>(p.y) - a.y) -
                    (static_cast<long double>(b.y) - a.y) * (static_cast<long double>(p.x) - a.x);
                check(cross >= 0, "all inputs inside or on each hull half-plane");
            }
        }
        std::shuffle(points.begin(), points.end(), random);
        auto shuffled = convexHull(points);
        check(hull.size() == shuffled.size(), "order independent hull size");
        for (size_t i = 0; i < hull.size(); ++i)
            check(hull[i].x == shuffled[i].x && hull[i].y == shuffled[i].y,
                  "order independent hull vertices");
    }
    bool caught = false;
    try {
        convexHull({{0, 0}, {std::numeric_limits<double>::infinity(), 1}});
    } catch (const std::invalid_argument &) {
        caught = true;
    }
    check(caught, "nonfinite hull input rejected");
}
