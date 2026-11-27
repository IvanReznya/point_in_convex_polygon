#include "check.h"
#include "geometry/point_classification.h"
#include "geometry/polygons.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <random>
using namespace geometry;
int main() {
    std::vector<Point> square{{0, 0}, {10, 0}, {10, 10}, {0, 10}};
    check(locateInConvexPolygon(square, {5, 5}) == PointLocation::Inside, "inside");
    check(locateInConvexPolygon(square, {15, 5}) == PointLocation::Outside, "outside");
    for (auto p :
         {Point{0, 5}, Point{10, 5}, Point{5, 0}, Point{5, 10}, Point{0, 0}, Point{10, 10}})
        check(locateInConvexPolygon(square, p) == PointLocation::Boundary, "edges and vertices");
    check(locateInConvexPolygon(square, {10.3, 5}, .5) == PointLocation::Boundary,
          "outside but within edge tolerance");
    check(locateInConvexPolygon(square, {9.7, 5}, .5) == PointLocation::Boundary,
          "inside but within edge tolerance");
    check(locateInConvexPolygon(square, {10.6, 5}, .5) == PointLocation::Outside,
          "outside tolerance");
    check(locateInConvexPolygon(square, {10.3, 10.3}, .5) == PointLocation::Boundary,
          "near corner");
    check(locateInConvexPolygon(square, {10.4, 10.4}, .5) == PointLocation::Outside,
          "corner tolerance uses Euclidean distance");
    check(locateInConvexPolygon(square, {20, .01}, .1) == PointLocation::Outside,
          "edge extension is not boundary");
    check(locateInConvexPolygon(square, {10, 5}, 0) == PointLocation::Boundary,
          "zero tolerance exact edge");
    std::reverse(square.begin(), square.end());
    check(locateInConvexPolygon(square, {5, 5}) == PointLocation::Inside, "clockwise polygon");
    square.push_back(square.front());
    check(locateInConvexPolygon(square, {5, 5}) == PointLocation::Inside,
          "repeated closing vertex");
    check(locateInConvexPolygon({}, {0, 0}) == PointLocation::Outside, "empty polygon");
    check(locateInConvexPolygon({{1, 1}}, {1, 1}) == PointLocation::Boundary,
          "single point boundary");
    check(locateInConvexPolygon({{1, 1}}, {2, 2}) == PointLocation::Outside,
          "single point outside");
    check(locateInConvexPolygon({{0, 0}, {10, 0}}, {5, .1}, .2) == PointLocation::Boundary,
          "segment tolerance");
    check(locateInConvexPolygon({{0, 0}, {5, 0}, {10, 0}}, {20, 0}) == PointLocation::Outside,
          "collinear extension outside");
    check(locateInConvexPolygon({{0, 0}, {5, 0}, {10, 0}}, {5, 1}) == PointLocation::Outside,
          "collinear set has no interior");
    std::vector<Point> triangle{{0, 0}, {10, 0}, {0, 10}};
    check(locateInConvexPolygon(triangle, {2, 2}) == PointLocation::Inside, "triangle interior");
    check(locateInConvexPolygon(triangle, {6, 6}) == PointLocation::Outside,
          "bounding box is insufficient");
    check(locateInConvexPolygon(triangle, {5, 5}) == PointLocation::Boundary, "sloped edge");
    std::vector<Point> translated{
        {1e12, 1e12}, {1e12 + 10, 1e12}, {1e12 + 10, 1e12 + 10}, {1e12, 1e12 + 10}};
    check(locateInConvexPolygon(translated, {1e12 + 5, 1e12 + 5}) == PointLocation::Inside,
          "large translation");
    // Допуск измеряется в расстоянии: длина ребра не меняет его толщину.
    check(locateInConvexPolygon({{0, 0}, {1000000, 0}, {1000000, 10}, {0, 10}}, {500000, -.3},
                                .5) == PointLocation::Boundary,
          "long edge distance tolerance");
    bool caught = false;
    try {
        locateInConvexPolygon(triangle, {1, 1}, -1);
    } catch (const std::invalid_argument &) {
        caught = true;
    }
    check(caught, "negative tolerance rejected");
    caught = false;
    try {
        locateInConvexPolygon(triangle, {std::numeric_limits<double>::infinity(), 1});
    } catch (const std::invalid_argument &) {
        caught = true;
    }
    check(caught, "nonfinite point rejected");
    std::mt19937 random(42);
    std::uniform_real_distribution<double> value(-20, 20);
    const std::vector<Point> referenceSquare{{0, 0}, {10, 0}, {10, 10}, {0, 10}};
    for (int i = 0; i < 1000; ++i) {
        Point p{value(random), value(random)};
        auto expected = p.x > 0 && p.x < 10 && p.y > 0 && p.y < 10 ? PointLocation::Inside
                                                                   : PointLocation::Outside;
        check(locateInConvexPolygon(referenceSquare, p, 0) == expected,
              "random rectangle classification");
    }
    std::cout << "Point classification: all checks passed\n";
}
