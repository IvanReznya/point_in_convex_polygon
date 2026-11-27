#pragma once
#include "geometry/point.h"
#include <vector>
namespace geometry {
enum class PointLocation { Outside, Inside, Boundary };
// Вершины выпуклого контура в любом направлении обхода.
// tolerance — расстояние до границы в единицах координат, а не допуск площади.
// Пустая оболочка не содержит точек; точка/отрезок могут дать только Boundary или Outside.
PointLocation locateInConvexPolygon(const std::vector<Point> &polygon, Point point,
                                    double tolerance = 1e-7);
} // namespace geometry
