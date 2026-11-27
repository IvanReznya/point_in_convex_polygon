#pragma once
#include "geometry/point.h"
#include <vector>
namespace geometry {
// Против часовой стрелки, без повторения первой вершины и внутренних коллинеарных точек.
std::vector<Point> convexHull(std::vector<Point> points);
double polygonArea(const std::vector<Point> &polygon);
double polygonPerimeter(const std::vector<Point> &polygon);
} // namespace geometry
