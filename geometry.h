#pragma once
#include <cmath>
#include <algorithm>
#include <numbers>
using namespace std;
//
const double EPS = 1e-9;
struct Point
{
    double x,
        y;
};
struct Rect
{
    Point center;
    double width,
        height,
        angle_degree;
    double half_width,
        half_height,
        cos_a,
        sin_a;
    Point corners[4];
};
inline Point transformToLocalCoordinates(const Rect& r, const Point& point_map)
{   // Перевести точку из координат карты в локальные координаты прямоугольника r (начало — в центре r, оси вдоль его сторон)
    double new_x = point_map.x - r.center.x,
        new_y = point_map.y - r.center.y;
    return { new_x * r.cos_a + new_y * r.sin_a, -new_x * r.sin_a + new_y * r.cos_a };
}
inline Point transformToMapCoordinates(const Rect& r, const Point& point_local)
{   // Перевести вершину прямоугольника из его локальных координат в координаты на карте
    double new_x = r.center.x + point_local.x * r.cos_a - point_local.y * r.sin_a,
        new_y = r.center.y + point_local.x * r.sin_a + point_local.y * r.cos_a;
    return { new_x, new_y };
}
inline Rect makeRect(const double cx, const double cy, const double width, const double height, const double angle_degree)
{   //Функция построения прямоугольника
    double angle_radians = angle_degree * numbers::pi / 180,
        half_width = width / 2.0,
        half_height = height / 2.0,
        cos_a = cos(angle_radians),
        sin_a = sin(angle_radians);
    // Вершины записаны пока только в локальных координатах прямоугольника
    Rect rect = { {cx, cy}, width, height, angle_degree, half_width, half_height, cos_a, sin_a,
        {{half_width, half_height},{-half_width, half_height},{-half_width, -half_height},{half_width, -half_height}} };
    rect.corners[0] = transformToMapCoordinates(rect, rect.corners[0]);
    rect.corners[1] = transformToMapCoordinates(rect, rect.corners[1]);
    rect.corners[2] = transformToMapCoordinates(rect, rect.corners[2]);
    rect.corners[3] = transformToMapCoordinates(rect, rect.corners[3]);
    return rect;
}
inline bool isPointInRect(const Rect& r, const Point& p)
{   // Проверка, находится ли точка внутри прямоугольника или на его границе (с погрешностью EPS)
    Point local_p = transformToLocalCoordinates(r, p);
    if ((fabs(local_p.x) <= r.half_width + EPS) && (fabs(local_p.y) <= r.half_height + EPS))
    {
        return true;
    }
    return false;
}
inline double getDistToRect(const Rect& r, const Point& p)
{   // Получить расстояние от точки до прямоугольника
    Point local_p = transformToLocalCoordinates(r, p);
    double ex = max(fabs(local_p.x) - r.half_width, 0.0);
    double ey = max(fabs(local_p.y) - r.half_height, 0.0);
    return sqrt(ex * ex + ey * ey);
}
inline bool checkLineCrossWall(const double start_coordinate, const double coordinate_change, const double half_wall_length, double& t_start, double& t_end)
{   // Проверяем пересечение отрезка ab и прямоугольника по одной из осей координат
    if (fabs(coordinate_change) < EPS)
    { // По данной оси координата почти или не изменяется -> проверяем, что мы достаточно далеко в одной точке (=на всем пути)
        if (fabs(start_coordinate) > half_wall_length + EPS)
            return false;
        else
            return true;
    }
    // Вместо сравнения -half_wall_length <= t_i <= half_wall_length по x и y c последующим отдельным пересечением 
    // мы сразу делаем пересечение [t_start, t_end] и [t_left, t_right] сразу на месте. Вместо передачи 4 координат для 2 отрезков
    // и 1 пересечения мы делаем 2 пересечения и сохраняем 2 координаты для 1 отрезка
    double t_left = (-half_wall_length - start_coordinate) / coordinate_change,
        t_right = (half_wall_length - start_coordinate) / coordinate_change;
    if (t_left > t_right)
        swap(t_left, t_right);
    // Сужаем допустимый интервал параметра отрезка по текущей оси
    t_start = max(t_start, t_left);
    t_end = min(t_end, t_right);
    return (t_start <= t_end + EPS);
}
inline bool checkRectIntersectsLine(const Rect& r, const Point& a, const Point& b)
{   // Проверить, имеет ли отрезок ab общие точки с прямоугольником r
    Point local_a = transformToLocalCoordinates(r, a),
        local_b = transformToLocalCoordinates(r, b);
    double t0 = 0.0,
        t1 = 1.0;
    if (!checkLineCrossWall(local_a.x, local_b.x - local_a.x, r.half_width, t0, t1)) return false;
    if (!checkLineCrossWall(local_a.y, local_b.y - local_a.y, r.half_height, t0, t1)) return false;
    return true;
}
//