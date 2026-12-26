#pragma once
#include <vector>
#include <random>
#include <chrono>
#include <stdexcept>
#include <algorithm>
#include "user_data_structs.h"
#include "placement.h"
using namespace std;
//
const int ITERATIONS_PER_NODE = 8000;
const double NEW_SPHERE_MAX_PERCENTAGE = 0.609;
struct NodesPlacementParams {
    int n = -1;                        // число узлов
    double r = -1;                     // радиус связи
    double h = -1;               // шаг сетки площади
    int iterations = -1;      // итерации отжига
    double temperature_portion = 0.018;      // начальная температура как доля круга
    double temperature_end = 0.1;         // конечная температура
    unsigned seed = 1;           // для повторяемости
};
struct ResultField
{   // Промежуточная структура для описания результатов
    string description;
    double value;
    string measurement_unit;
};
struct NodesPlacementResult {
    vector<Point> nodes;    // Координаты узлов
    Grid grid;              // Сетка с покрытием
    double calc_time = 0;   // Время работы placeNodes в секундах
    // Площадь в условных единицах
    double D_area = 0,  // Площадь круга (с учетом препятствий)
        region_area = 0;// Площадь выбранной части (без препятствий)
    //
    double covered_area = 0;    // Покрытая площадь в условных единицах
    //
    double percent_of_D = 0;        // Процент от площади D = covered_area / D_area * 100
    double percent_of_region = 0;   // Процент региона = covered_area / region_area * 100
    //
    double upper_bound_nodes_area = 0,  // Площадь, которую могут покрыть n узлов в лучшем случае
        upper_bound_area = 0,           // Верхняя оценка покрытой площади = min(region_area, upper_bound_nodes_area)
        percent_of_upper_bound = 0;     // Покрытая площадь в процентах от верхней оценки = covered_area / upper_bound_area * 100
    // Описание
    vector<ResultField> describeResultFields() const
    {   // Возвращает результат в виде краткого текстового описания, значения и единицы измерения
        vector<ResultField> fields;
        fields.push_back({ "Время расчёта", calc_time, "с" });
        fields.push_back({ "Поставлено узлов", (double) nodes.size(), "шт." });
        fields.push_back({ "Площадь D", D_area, "у.е. кв." });
        fields.push_back({ "Площадь выбранной части", region_area, "у.е. кв." });
        fields.push_back({ "Покрытая площадь", covered_area, "у.е. кв." });
        fields.push_back({ "Предельная площадь по числу узлов", upper_bound_nodes_area, "у.е. кв." });
        fields.push_back({ "Верхняя оценка покрытия", upper_bound_area, "у.е. кв." });
        fields.push_back({ "Процент от D", percent_of_D, "%" });
        fields.push_back({ "Процент от выбранной части", percent_of_region, "%" });
        fields.push_back({ "Процент от верхней оценки", percent_of_upper_bound, "%" });
        return fields;
    }
    string toText(char separator = ' ')
    {   // Формирует текстовую сводку результата
        string struct_description = "";
        struct_description += "Поставлено узлов" + separator + to_string(nodes.size()) + separator + "шт.\n";
        struct_description += "Площадь D" + separator + to_string(D_area) + separator + "у.е.кв.\n";
        struct_description += "Площадь выбранной части" + separator + to_string(region_area) + separator + "у.е.кв.\n";
        struct_description += "Покрытая площадь" + separator + to_string(covered_area) + separator + "у.е.кв.\n";
        struct_description += "Предельная площадь по числу узлов" + separator + to_string(upper_bound_nodes_area) + separator + "у.е.кв.\n";
        struct_description += "Верхняя оценка покрытия" + separator + to_string(upper_bound_area) + separator + "у.е.кв.\n";
        struct_description += "Процент от D" + separator + to_string(percent_of_D) + separator + "%\n";
        struct_description += "Процент от выбранной части" + separator + to_string(percent_of_region) + separator + "%\n";
        struct_description += "Процент от верхней оценки" + separator + to_string(percent_of_upper_bound) + separator + "%\n";
        return struct_description;
    }
};
// Вспомогательные (применяемые один раз за весь запуск программы) функции
inline int countCellsInCircle(const double h, const double r)
{   // Считает центры клеток, попавшие в круг заданного радиуса, на заданной сетке
    int reserves = (int) floor(r / h);
    int counter = 0;
    const double r_sqr = (r - EPS) * (r - EPS);
    for (int x = - reserves; x <= + reserves; x += 1)
    {
        for (int y = - reserves; y <= + reserves; y += 1)
        {
            double dx = x * h, 
                dy = y * h;
            if (dx * dx + dy * dy <= r_sqr)
                counter++;
        }
    }
    return counter;
}
inline NodesPlacementParams getNodesPlacementParams(const RequiredValues& req_vals)
{   // Формирует параметры алгоритма из исходных значений
    NodesPlacementParams params;
    params.n = req_vals.n;
    params.r = req_vals.r;
    params.h = req_vals.r / req_vals.cells_per_r;
    params.iterations = req_vals.n * req_vals.iterations_per_node;
    params.seed = req_vals.seed_alg;
    return params;
}
// Функции проверок введенных аргументов
inline void checkNodesPlacementParams(const NodesPlacementParams& params)
{   // Проверяет допустимость параметров размещения
    if (params.n < 1)
    {
        throw invalid_argument("Выбрано неверное количество узлов (меньше 1)!");
    }
    if (params.r <= 0.0 || !isfinite(params.r))
    {
        throw invalid_argument("Выбран неверный радиус связи (неположительное, бесконечное или неопределенное число)!");
    }
    if (params.h <= 0.0 || !isfinite(params.h))
    {
        throw invalid_argument("Сетка на плоскости выбрана неверно (неположительное, бесконечное или неопределенное число)!");
    }
    if (params.iterations < 0)
    {
        throw invalid_argument("Выбрано неверное число итераций отжига (отрицательное число)!");
    }
}
inline void checkMap(const Map& user_map)
{   // Проверяет размеры карты и параметры её препятствий
    if (!isfinite(user_map.diameter))
    {
        throw invalid_argument("Выбранная карта имеет неверную запись диаметра (бесконечное или неопределенное число)!");
    }
    if (user_map.diameter < 1.0 || user_map.diameter > 1e6)
    {
        throw invalid_argument("Выбранная карта имеет неверную запись диаметра (меньше 1 или больше 1 000 000)!");
    }
    for (int i = 0; i < user_map.obstacles.size(); i++)
    {
        const Point& p = user_map.obstacles[i].center;
        const double width = user_map.obstacles[i].width,
            height = user_map.obstacles[i].height,
            angle_degree = user_map.obstacles[i].angle_degree;
        if (!isfinite(p.x))
        {
            throw invalid_argument("Препятствие №" + to_string(i) + " в заданной карте имеет неверно заданную координату x (бесконечное или неопределенное число)!");
        }
        if (!isfinite(p.y))
        {
            throw invalid_argument("Препятствие №" + to_string(i) + " в заданной карте имеет неверно заданную координату y (бесконечное или неопределенное число)!");
        }
        if (!isfinite(angle_degree))
        {
            throw invalid_argument("Препятствие №" + to_string(i) + " в заданной карте имеет неверно заданный угол наклона (бесконечное или неопределенное число)!");
        }
        if (!isfinite(width))
        {
            throw invalid_argument("Препятствие №" + to_string(i) + " в заданной карте имеет неверно заданную ширину (бесконечное или неопределенное число)!");
        }
        if (width <= 0.0)
        {
            throw invalid_argument("Препятствие №" + to_string(i) + " в заданной карте имеет неверно заданную ширину (неположительное число)!");
        }
        if (!isfinite(height))
        {
            throw invalid_argument("Препятствие №" + to_string(i) + " в заданной карте имеет неверно заданную высоту (бесконечное или неопределенное число)!");
        }
        if (height <= 0.0)
        {
            throw invalid_argument("Препятствие №" + to_string(i) + " в заданной карте имеет неверно заданную высоту (неположительное число)!");
        }
    }
}
// Функция размещения узлов: принимает на вход карту и параметры расстановки, а возвращает структуру с результатами
inline NodesPlacementResult placeNodes(const Map& user_map, const NodesPlacementParams& params)
{
    auto start_time = chrono::steady_clock::now();
    // Проверка правильности введеденных параметров и соответствие наложенным ограничениям
    checkNodesPlacementParams(params);
    // Проверка правильности введеденных параметров карты и препятствий
    checkMap(user_map);
    // Создание Копии карты подходящую под структуру в программе
    Map m;
    m.diameter = user_map.diameter;
    for (int i = 0; i < user_map.obstacles.size(); i++)
    {
        const Point& p = user_map.obstacles[i].center;
        const double width = user_map.obstacles[i].width,
            height = user_map.obstacles[i].height, 
            angle_degree = user_map.obstacles[i].angle_degree;
        m.obstacles.push_back(makeRect(p.x, p.y, width, height, angle_degree));
    }
    //
    NodesPlacementResult result;
    // Предподготовка расстановки
    Grid grid0 = buildGrid(m, params.h);    // Строим сетку (не является сеткой кандидатов в узлы)
    vector<int> reg_areas = labelRegions(grid0, m); // Помечаем количество регионов и их размеры на сетке.
    vector<Candidate> cands = getCandidatePositions(m, grid0, params.r);  // Определяем список кандидатов в узлы сетки. Кандидаты могут идти как по такой же сетке, так и по большей (менее точной)
    if (cands.size() == 0)  // Все заставлено пряпятствиями или щели слишком мелкие
        return {};
    mt19937 rng(params.seed);
    shuffle(cands.begin(), cands.end(), rng);
    vector<int> gains0 = getInitialCoverageGains(grid0, m, cands, params.r);// Получаем прирост в каждой точке, пока ничего не расставлено
    // Считаем промежуточный параметр того, сколько мы можем покрыть (без учета препятствий) и сортируем регионы
    double cells_in_circle = countCellsInCircle(params.h, params.r); // numbers::pi * params.r * params.r / (params.h * params.h) - идеальное значение
    double upper_bound_cells_by_node_count = cells_in_circle * (1 + NEW_SPHERE_MAX_PERCENTAGE * (params.n - 1)); // Бывшее B
    vector<pair<double, int>> order;   // Для каждого региона определяем, сколько максимум мы сможем покрыть
    for (int k = 0; k < reg_areas.size(); k++)
        order.push_back({ min((double)reg_areas[k], upper_bound_cells_by_node_count), k });
    sort(order.rbegin(), order.rend());// по убыванию предела
    // Жадный в каждом регионе, пока регион ещё может выиграть (если предыдущие регионы дали максимум A площади, а в следующем B<=A, то дальше не проверяем)
    int best_сover = -1,
        best_region = -1;
    Grid best_grid;          // Лучшая найденная расстановка
    vector<Point> best_nodes;// среди проверенных регионов
    for (int t = 0; t < order.size(); t++)
    {
        double limit = order[t].first;
        int reg = order[t].second;
        if (limit <= best_сover)
            break;   // эта и все следующие части не могут выиграть
        // "Выключаем" кандидатов чужих частей и проверяем, что в этом регионе вообще можно поставить узлы
        // (если в регионе слишком "узкие" проходы, то она не подходит)
        vector<int> gains = gains0;
        bool have_candidates = false;
        for (int i = 0; i < cands.size(); i++)
        {
            if (cands[i].region != reg)
                gains[i] = -1;
            else
                have_candidates = true;
        }
        if (!have_candidates)
            continue;   // В регионе нет ни одного допустимого места
        // Выбираем точку старта
        int start = openStart(gains);
        Grid g = grid0;   // "чистая" копия сетки для этой части
        vector<Point> nodes = greedyPlace(g, m, cands, gains, params.n, params.r, start);
        //
        if (g.covered_cells_count > best_сover)
        {
            best_сover = g.covered_cells_count;
            best_region = reg;
            best_grid = g;
            best_nodes = nodes;
        }
    }
    if (best_region == -1)
        return {}; // Некуда ставить
    // Сохраняем лучшую часть
    result.grid = best_grid;
    result.nodes = best_nodes;

    // Отжиг только для лучшей части
    double initial_temperature = params.temperature_portion * cells_in_circle;
    simulateAnnealing(result.grid, m, result.nodes, params.r, best_region,
        params.iterations, initial_temperature, params.temperature_end, rng);
    removeUselessNodes(result.grid, m, result.nodes, params.r);
    // Заполнение результатов в структуру
    result.covered_area = result.grid.covered_cells_count * params.h * params.h;
    int cnt_D = 0;
    for (int i = 0; i < result.grid.size * result.grid.size; i++)
        if (result.grid.cells[i].is_inside_D)
            cnt_D++;
    result.D_area = cnt_D * params.h * params.h;
    result.region_area = reg_areas[best_region] * params.h * params.h;
    result.upper_bound_nodes_area = upper_bound_cells_by_node_count * params.h * params.h;
    result.upper_bound_area = min(result.region_area, result.upper_bound_nodes_area);
    result.percent_of_D = result.covered_area / result.D_area * 100;
    result.percent_of_region = min(100.0, result.covered_area / result.region_area * 100);
    result.percent_of_upper_bound = min(100.0, result.covered_area / result.upper_bound_area * 100.0);
    result.calc_time = chrono::duration<double>(chrono::steady_clock::now() - start_time).count();
    return result;
}
//