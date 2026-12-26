#pragma once
#include <vector>
#include <queue>
#include <cmath>
#include <algorithm>
#include <omp.h>
#include "map.h"
using namespace std;
const int IMAGE_SIZE = 800; //Сторона изображений результата (svg, bmp) в пикселях
//
enum NodeActions
{   // Режимы работы с узлами: поставить или убрать узел. Значения такие, т.к. прибавляются к счетчику cell.times_covered
    REMOVE = -1,
    PLACE = 1
};
struct Cell
{   // Квадрат со стороной h. Условная единица измерения на карте, по которым расчитывается покрытия карты сетью
    bool is_inside_D = false;   // флаг: центр клетки внутри круга D?
    bool is_coverable = false;  // флаг: внутри D И не внутри препятствия?
    int times_covered = 0;      // сколько узлов покрывают данную клетку
    int region = -1;            // к какому региону принадлежит клетка
};
struct Grid
{   // Сетка клеток, покрывающая квадрат со стороной 2R, хранит состояние каждой клетки и число покрытых клеток
    double h = 0;               // шаг сетки
    int size = 0;               // клеток по одной стороне
    double R = 0;               // радиус круга
    vector<Cell> cells = {};    // все клетки поля, клетка (i, j) хранится под номером i * size + j, i — номер по оси x, j — по оси y
    int covered_cells_count = 0;// количество покрытых клеток
};
inline Point getCellCenter(const Grid& g, const int i, const int j)
{   // Координаты центра клетки (i, j) на карте
    double x = -g.R + (i + 0.5) * g.h,
        y = -g.R + (j + 0.5) * g.h;
    return { x,y };
}
inline Grid buildGrid(const Map& m, const double h)
{   // Строит сетку для карты m с данной h, создавая клетки и помечая их флаги
    double R = m.diameter / 2.0;
    int size = (int)ceil(2 * R / h);
    Grid grid;
    grid.h = h;
    grid.R = R;
    grid.size = size;
    grid.cells.resize(size * size);
    for (int i = 0; i < size; i++)
    {
        for (int j = 0; j < size; j++)
        {
            Point p = getCellCenter(grid, i, j);
            grid.cells[i * size + j].is_inside_D = (p.x * p.x + p.y * p.y <= R * R);
            grid.cells[i * size + j].is_coverable = grid.cells[i * size + j].is_inside_D;
            if (!grid.cells[i * size + j].is_coverable) continue;
            for (const Rect& obst : m.obstacles)
                if (isPointInRect(obst, p))
                {
                    grid.cells[i * size + j].is_coverable = false;
                    break;
                }
        }
    }
    return grid;
}
inline vector<int> getObstaclesNearNode(const Map& m, const Point& p, const double r)
{   // Получить номера препятствий, расстояние до которых от точки p не больше r
    vector<int> nearby_obst_inds;   // Индексы препятствий в пределах радиуса узла
    for (int k = 0; k < m.obstacles.size(); k++)
        if (getDistToRect(m.obstacles[k], p) <= r + EPS)
            nearby_obst_inds.push_back(k);
    return nearby_obst_inds;
}
inline void getNodeShadows(const vector<Rect>& obstacles, vector<int> nearby_obst_inds, const Point& node,
    vector<pair<const Point*, const Point*>>& obstacles_lines, vector<vector<pair<const Point*, const Point*>>>& inner_walls)
{   // Определяет границы теней от препятствий для заданного узла
    for (int i : nearby_obst_inds)
    {
        // Углы для прямых
        for (const Point& curr_corner : obstacles[i].corners)
        {
            bool is_anything_to_the_right = false,
                is_anything_to_the_left = false;
            // Вычисляем вектора (от центра к углум прямоугольника) и смотрим, как они лежат
            double ax = curr_corner.x - node.x,
                ay = curr_corner.y - node.y;
            for (const Point& other_corner : obstacles[i].corners)
            {
                double bx = other_corner.x - node.x,
                    by = other_corner.y - node.y;
                double direction = ax * by - ay * bx;
                if (direction > 0)
                    is_anything_to_the_left = true;
                else if (direction < 0)
                    is_anything_to_the_right = true;
            }
            if (is_anything_to_the_left && is_anything_to_the_right)
                continue;   // Угол не скраю, пропускаем
            if (is_anything_to_the_left) // Крайний правый угол, т.к. есть только левее или на той же прямой
                obstacles_lines[i].second = &curr_corner;
            else // Крайний левый угол, т.к. остальное правее или на той же прямой
                obstacles_lines[i].first = &curr_corner;
        }
        // Углы для внутренних сторон
        for (int j = 0; j < 4; j++)
        {
            const Point& point_a = obstacles[i].corners[j];
            const Point& point_b = obstacles[i].corners[(j + 1) % 4];
            double abx = point_b.x - point_a.x,
                aby = point_b.y - point_a.y;
            double node_direction = abx * (node.y - point_a.y) - aby * (node.x - point_a.x);
            double rect_center_direction = abx * (obstacles[i].center.y - point_a.y) - aby * (obstacles[i].center.x - point_a.x);
            if ((node_direction > 0 && rect_center_direction < 0) ||
                (node_direction < 0 && rect_center_direction > 0))
            {
                inner_walls[i].push_back(make_pair(&point_a, &point_b));
            }
        }
    }
}
inline vector<pair<int, int>> applyNode(Grid& g, const Map& m, const Point& node, const double r, NodeActions action)
{   // Поставить или убрать узел с изменением покрытия клеток
    vector<pair<int, int>> changed_cells;   // Индексы клеток, для которых изменился счётчик покрытия
    vector<int> nearby_obst_inds = getObstaclesNearNode(m, node, r);
    const int j_min = max(0, (int)ceil((node.y - (r - EPS) + g.R) / g.h - 0.5)),
        j_max = min(g.size - 1, (int)floor((node.y + (r - EPS) + g.R) / g.h - 0.5));
    changed_cells.reserve((j_max - j_min + 1) * min(g.size, static_cast<int>(ceil(2 * r / g.h)) + 1));
    const double r_sqr = (r - EPS) * (r - EPS);
    //
    vector<pair<const Point*, const Point*>> obstacles_lines(m.obstacles.size());
    vector<vector<pair<const Point*, const Point*>>> inner_walls(m.obstacles.size());
    getNodeShadows(m.obstacles, nearby_obst_inds, node, obstacles_lines, inner_walls);
    //
    vector<pair<int, int>> visible_ranges;  // Хранения на всех препятствиях
    vector<pair<int, int>> remaining_ranges;// Хранение в течении 1 итерации (препятствия)
    for (int j = j_min; j <= j_max; ++j) 
    {
        double y = -g.R + (j + 0.5) * g.h,
            dy = y - node.y;
        double dx_sqr_max = r_sqr - dy * dy;
        if (dx_sqr_max < 0)
            continue;
        double dx_max = sqrt(dx_sqr_max);
        int i_min = max(0, (int)ceil((node.x - dx_max + g.R) / g.h - 0.5)),
            i_max = min(g.size - 1, (int)floor((node.x + dx_max + g.R) / g.h - 0.5));
        if (i_min > i_max)
            continue;
        visible_ranges.clear();
        visible_ranges.push_back(make_pair(i_min, i_max));
        // Первая и последняя клетка строки
        Point first_cell = getCellCenter(g, i_min, j);
        Point last_cell = getCellCenter(g, i_max, j);
        for (int k : nearby_obst_inds)
        {
            double shadow_x_min = first_cell.x;
            double shadow_x_max = last_cell.x;
            // Сначала проверим, может ли текущее препятствие вообще загораживать строку
            const Point* corner = obstacles_lines[k].first;
            double ax = (*corner).x - node.x,
                ay = (*corner).y - node.y;
            double side_first = ax * (first_cell.y - node.y) - ay * (first_cell.x - node.x),
                side_last = ax * (last_cell.y - node.y) - ay * (last_cell.x - node.x);
            if (side_first > 0 && side_last > 0)
                continue; // Вся строка лежит левее левой линии
            // Может что-то загородить, запоминаем где
            if (side_first > 0 || side_last > 0)
            {
                const double x_cross = node.x + ax * (first_cell.y - node.y) / ay;
                if (side_first > 0)
                    shadow_x_min = x_cross;
                else
                    shadow_x_max = x_cross;
            }
            // Проверяем вторую границу
            corner = obstacles_lines[k].second;
            ax = (*corner).x - node.x;
            ay = (*corner).y - node.y;
            side_first = ax * (first_cell.y - node.y) - ay * (first_cell.x - node.x);
            side_last = ax * (last_cell.y - node.y) - ay * (last_cell.x - node.x);
            if (side_first < 0 && side_last < 0)
                continue; // Вся строка лежит правее правой линии
            // Запоминаем, что может загородить вторая граница
            if (side_first < 0 || side_last < 0)
            {
                const double x_cross = node.x + ax * (first_cell.y - node.y) / ay;
                if (side_first < 0)
                    shadow_x_min = max(shadow_x_min, x_cross);
                else
                    shadow_x_max = min(shadow_x_max, x_cross);
            }
            // Если рассматривая строка находится от препятствия с другой стороны относительно центра
            if (shadow_x_min > shadow_x_max)
                continue;
            // Проверяем влияние внутренних стенок (может быть 1 или 2)
            bool is_shadow_empty = false;
            for (const pair<const Point*, const Point*>& wall : inner_walls[k])
            {
                const Point& center = m.obstacles[k].center;
                // Сначала находим сторону (вектор)
                const Point& a = *wall.first;
                const Point& b = *wall.second;
                double abx = b.x - a.x,
                    aby = b.y - a.y;
                // Вычисляем положение относительно найденной стороны:
                double side_center = abx * (center.y - a.y) - aby * (center.x - a.x),// точки центра
                    side_min = abx * (y - a.y) - aby * (shadow_x_min - a.x),        // точки (shadow_x_min, y)
                    side_max = abx * (y - a.y) - aby * (shadow_x_max - a.x);        // точки (shadow_x_max, y)
                bool is_left_before_wall = side_min * side_center < 0,
                    is_right_before_wall = side_max * side_center < 0;
                // Проверяем положение точек
                if (is_left_before_wall && is_right_before_wall)
                {   // Оба конца участка "перед" стенкой (и всё между ними тоже)
                    is_shadow_empty = true;
                    break;
                }
                if (is_left_before_wall || is_right_before_wall)
                {   // Границы по разные стороны - значит есть еще лишние клетки
                    const double x_cross = a.x + (y - a.y) * abx / aby;
                    if (is_left_before_wall)
                        shadow_x_min = x_cross;
                    else
                        shadow_x_max = x_cross;
                }
            }
            if (is_shadow_empty)
                continue; // Это препятствие уже не повлияет
            int shadow_i_min = max(i_min, (int)ceil((shadow_x_min + g.R) / g.h - 0.5)),
                shadow_i_max = min(i_max, (int)floor((shadow_x_max + g.R) / g.h - 0.5));
            if (shadow_i_min > shadow_i_max)
                continue;

            remaining_ranges.clear();
            for (pair<int, int> rng : visible_ranges)
            {
                if (rng.second < shadow_i_min || rng.first > shadow_i_max)
                {
                    remaining_ranges.push_back(rng);
                    continue; // Нет пересечений
                }
                if (rng.first < shadow_i_min)
                    remaining_ranges.push_back(make_pair(rng.first, shadow_i_min - 1));
                if (rng.second > shadow_i_max)
                    remaining_ranges.push_back(make_pair(shadow_i_max + 1, rng.second));
            }
            swap(remaining_ranges, visible_ranges);

        }
        // Остались только видимые клетки
        for (pair<int, int> rng : visible_ranges)
        {
            for (int i = rng.first; i <= rng.second; i++)
            {
                if (!g.cells[i * g.size + j].is_coverable)
                    continue;
                changed_cells.push_back(make_pair(i, j));
                g.cells[i * g.size + j].times_covered += action;
                if (action == PLACE && g.cells[i * g.size + j].times_covered == 1)
                    g.covered_cells_count++;
                else if (action == REMOVE && g.cells[i * g.size + j].times_covered == 0)
                    g.covered_cells_count--;
            }
        }
    }
    return changed_cells;
}
inline void reapplyNode(Grid& g, const vector<pair<int, int>>& cells_coordinates, NodeActions action)
{   // Убрать узел обратно или поставить заново убранный узел
    for (const pair<int, int>& coords : cells_coordinates)
    {
        Cell& cell = g.cells[coords.first * g.size + coords.second];
        cell.times_covered += action;
        if (action == PLACE && cell.times_covered == 1)
            g.covered_cells_count++;
        else if (action == REMOVE && cell.times_covered == 0)
            g.covered_cells_count--;
    }
}
inline vector<int> labelRegions(Grid& g, const Map& m)
{   // Разбивает сетку на регионы (область внутри D, недостижимая из других регионов), считает количество клеток в них
    vector<int> region_sizes;   // Количество клеток в каждом регионе по его номеру
    for (int i = 0; i < g.size; i++)
    {
        for (int j = 0; j < g.size; j++)
        {
            if (g.cells[i * g.size + j].is_coverable && g.cells[i * g.size + j].region == -1)
            {
                int current_reg_idx = region_sizes.size(),
                    region_size = 1;
                g.cells[i * g.size + j].region = current_reg_idx;
                queue<pair<int, int>> region_cells_queue;
                region_cells_queue.push(make_pair(i, j));
                const int di[4] = { 1, -1, 0,  0 };
                const int dj[4] = { 0,  0, 1, -1 };
                // Определяем все клетки текущего региона через обход в ширину доступных соседних клеток
                while (!region_cells_queue.empty())
                {
                    pair<int, int> current_cell_index = region_cells_queue.front();
                    region_cells_queue.pop();
                    for (int d = 0; d < 4; d++)
                    {
                        int ni = current_cell_index.first + di[d],
                            nj = current_cell_index.second + dj[d];
                        if (ni < 0 || ni >= g.size || nj < 0 || nj >= g.size)
                            continue;
                        if (g.cells[ni * g.size + nj].is_coverable && g.cells[ni * g.size + nj].region == -1)
                        {
                            bool is_cell_reachable = true;
                            for (const Rect& obst : m.obstacles)
                            {
                                if (checkRectIntersectsLine(obst, getCellCenter(g, current_cell_index.first, current_cell_index.second), getCellCenter(g, ni, nj)))
                                {
                                    is_cell_reachable = false;
                                    break;
                                }
                            }
                            if (is_cell_reachable)
                            {
                                region_size++;
                                g.cells[ni * g.size + nj].region = current_reg_idx;
                                region_cells_queue.push(make_pair(ni, nj));
                            }
                        }
                    }
                }
                region_sizes.push_back(region_size);
            }
        }
    }
    return region_sizes;
}
inline int gainCoverageVirtually(const Grid& g, const Map& m, const Point& node, const double r)
{   // Считает сколько ещё не покрытых клеток покрыл бы узел, поставленный в точку node
    vector<int> nearby_obst_inds = getObstaclesNearNode(m, node, r);
    int gain = 0;
    int i_min = max(0, (int)floor((node.x - r + g.R) / g.h)),
        i_max = min(g.size - 1, (int)floor((node.x + r + g.R) / g.h)),
        j_min = max(0, (int)floor((node.y - r + g.R) / g.h)),
        j_max = min(g.size - 1, (int)floor((node.y + r + g.R) / g.h));
    const double r_sqr = (r - EPS) * (r - EPS);
    for (int i = i_min; i <= i_max; i++)
    {
        for (int j = j_min; j <= j_max; j++)
        {
            if (!g.cells[i * g.size + j].is_coverable)
                continue;   // Клетка непокрываема
            if (g.cells[i * g.size + j].times_covered > 0)
                continue;   // Клетка уже покрыта, счетчик не увеличит
            Point p = getCellCenter(g, i, j);
            double dx = node.x - p.x,
                dy = node.y - p.y;
            if (dx * dx + dy * dy > r_sqr)
                continue;
            bool is_cell_visible = true;
            for (int k : nearby_obst_inds)
                if (checkRectIntersectsLine(m.obstacles[k], node, p))
                {
                    is_cell_visible = false;
                    break;
                }
            if (!is_cell_visible)
                continue;
            gain++;
        }
    }
    return gain;
}
//