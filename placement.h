#pragma once
#include <vector>
#include <random>
#include <queue>
#include <algorithm>
#include <cmath>
#include "coverage.h"
using namespace std;
//
struct Candidate
{   // Точка, в которой можно размещать узел (не учитывает связность; такой точки может не быть в списке клеток Grid)
    Point p;
    int region;   // в какой части карты стоит кандидат
};
// Вспомогательные
inline vector<Candidate> getCandidatePositions(const Map& m, const Grid& g, const double r)
{   // Собирает допустимые начальные позиции на сетке кандидатов
    vector<Candidate> candidates;
    double eps = clamp(0.01 * r, 1e-6 * m.diameter, 0.001 * m.diameter),
        step = max(r / 10, g.h);
    for (double x = -g.R + step / 2.0; x < g.R; x += step)  
    {
        for (double y = -g.R + step / 2.0; y < g.R; y += step)
        {
            Point p = { x,y };
            if (x * x + y * y > g.R * g.R)
                continue;
            bool is_obst_close = false;
            for (const Rect& obst : m.obstacles)
            {
                if (getDistToRect(obst, p) < eps)
                {
                    is_obst_close = true;
                    break;
                }
            }
            if (is_obst_close)
                continue;
            int i = (int)floor((x + g.R) / g.h),
                j = (int)floor((y + g.R) / g.h);
            int region = g.cells[i * g.size + j].region;
            if (region == -1)
                continue;
            candidates.push_back({ p, region });
        }
    }
    return candidates;
}
inline bool isPointsLinked(const Map& m, const Point& a, const Point& b, const double r)
{   // Проверяет, возможна ли прямая связь между двумя точками (ни одно препятствие не мешает)
    double dx = b.x - a.x,
        dy = b.y - a.y;
    if (dx * dx + dy * dy > (r - EPS) * (r - EPS))
        return false;
    for (const Rect& obst : m.obstacles)
    {
        if (checkRectIntersectsLine(obst, a, b))
        {
            return false;
        }
    }
    return true;
}
inline vector<int> getInitialCoverageGains(const Grid& g, const Map& m, const vector<Candidate>& cands, const double r)
{   // Вычисляет начальный прирост покрытия для каждого кандидата (узлов еще нет) для текущей карты с препятствиями
    vector<int> gains(cands.size());
    for (int i = 0; i < cands.size(); i++)
    {
        gains[i] = gainCoverageVirtually(g, m, cands[i].p, r);
    }
    return gains;
}
inline vector<vector<int>> getGraphLinks(const Map& m, const vector<Point>& nodes, const double r)
{   // Строит список соседей каждого узла сети
    vector<vector<int>> graph_links(nodes.size());
    for (int i = 0; i < nodes.size(); i++)
        for (int j = 0; j < i; j++)
            if (isPointsLinked(m, nodes[i], nodes[j], r))
            {
                graph_links[i].push_back(j);
                graph_links[j].push_back(i);
            }
    return graph_links;
}
inline bool isGraphConnected(const vector<vector<int>>& graph_links, vector<char>& visited, vector<int>& node_inds)
{   // Проверяет, достижимы ли все узлы из одного начального узла
    if (graph_links.empty())
        return true;
    fill(visited.begin(), visited.end(), 0);
    int first = 0;
    int end = 0;
    visited[0] = 1;
    node_inds[end++] = 0;
    // Обходим очередь обнаруженных узлов, добавляя ещё не посещённых соседей
    while (first < end)
    {
        int u = node_inds[first++];
        for (int v : graph_links[u])
        {
            if (visited[v])
                continue;

            visited[v] = 1;
            node_inds[end++] = v;
        }
    }
    return end == graph_links.size();
}
inline void updateNodeLinks(vector<vector<int>>& graph_links, const vector<int>& node_links, const int k)
{   // Обновляет связи перемещённого узла и списки его соседей
    for (const int node : graph_links[k])
    {
        vector<int>::iterator it = find(graph_links[node].begin(), graph_links[node].end(), k);
        if(it!=graph_links[node].end())
            graph_links[node].erase(it);
    }
    graph_links[k] = node_links;
    for (const int node : node_links)
    {
        graph_links[node].push_back(k);
    }
}
inline bool isNodePositionValid(const Map& m, const Grid& g, const Point& p, const double r, const int region)
{   // Проверяет допустимость позиции узла в заданном регионе?
    double eps = clamp(0.01 * r, 1e-6 * m.diameter, 0.001 * m.diameter);
    if (p.x * p.x + p.y * p.y > g.R * g.R)
        return false;
    int i = (int)floor((p.x + g.R) / g.h),
        j = (int)floor((p.y + g.R) / g.h);
    if (g.cells[i * g.size + j].region != region)
        return false;
    for (const Rect& obst : m.obstacles)
    {
        if (getDistToRect(obst, p) < eps)
            return false;
    }
    return true;
}
inline int countNodeUniqueCoveredCells(const Grid& g, const Map& m, const Point& node, const double r)
{   // Считает клетки, покрытые только данным узлом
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
                continue;
            Point p = getCellCenter(g, i, j);
            double dx = node.x - p.x,
                dy = node.y - p.y;
            if (dx * dx + dy * dy > r_sqr)
                continue;
            bool visible = true;
            for (int k : nearby_obst_inds)
                if (checkRectIntersectsLine(m.obstacles[k], node, p))
                {
                    visible = false;
                    break;
                }
            if (!visible)
                continue;
            if (g.cells[i * g.size + j].times_covered == 1)
                gain++;
        }
    }
    return gain;
}
inline void markLinkedCandidates(const Map& m, const vector<Candidate>& cands, vector<bool>& connected, const Point& p, const double r)
{   // Отмечает кандидатов, имеющих прямую связь с добавленным узлом 
    for (int i = 0; i < cands.size(); i++)
    {
        if (connected[i])
            continue;
        if (isPointsLinked(m, cands[i].p, p, r))
            connected[i] = true;
    }
}
inline void resetNearbyCandidateGains(const vector<Candidate>& cands, vector<int>& gain_cache, const Point& p, const double r)
{   // Помечает для пересчёта оценки кандидатов вблизи нового узла (расстояние меньше 2r)
    for (int i = 0; i < cands.size(); i++)
    {
        double dx = cands[i].p.x - p.x,
            dy = cands[i].p.y - p.y;
        if (dx * dx + dy * dy < 4 * r * r)
            gain_cache[i] = -1;
    }
}
inline void removeUselessNodes(Grid& g, const Map& m, vector<Point>& nodes, const double r)
{   // Удаляет узлы, без которых сохраняются покрытие и связность
    for (int i = 0; i < nodes.size(); i++)
    {
        const Point& p = nodes[i];
        int uniq_cov = countNodeUniqueCoveredCells(g, m, p, r);
        if (uniq_cov == 0)
        {
            vector<Point> new_nodes = nodes;
            new_nodes.erase(new_nodes.begin() + i);
            //
            const auto graph_links = getGraphLinks(m, new_nodes, r);
            vector<char> visited(graph_links.size());
            vector<int> node_inds(graph_links.size());
            //
            if (isGraphConnected(graph_links, visited, node_inds))
            {
                applyNode(g, m, p, r, REMOVE);
                nodes.erase(nodes.begin() + i);
                i--;
            }
        }
    }
}
// Подбор стартовой точки
inline int openStart(const vector<int>& gains)
{   // Выбирает стартового кандидата с наибольшим приростом покрытия
    int max_gain = gains[0], max_ind = 0;
    for (int i = 1; i < gains.size(); i++)
    {
        if (gains[i] > max_gain)
        {
            max_ind = i;
            max_gain = gains[i];
        }
    }
    return max_ind;
}
// Методы поиска и оптимизации

//#include "svg.h"
inline vector<Point> greedyPlace(Grid& g, const Map& m, const vector<Candidate>& cands, const vector<int>& initial_gains,int n, double r, int start_ind)
{   // Строит связную расстановку, выбирая позиции по приросту покрытия
    vector<bool> connected(cands.size(), false);    // Кандидаты, связанные хотя бы с одним размещённым узлом
    vector<int> gain_cache = initial_gains;  // Прирост покрытия каждого кандидата. Значение -1 требует пересчёта
    // Старт из первой клетки с наибольшим пространством вокруг (первая точка)
    if (cands.size() == 0 || start_ind < 0 || start_ind >= cands.size())
        return {};
    vector<Point> nodes;
    vector<bool> used(cands.size(), false);
    // Ставим первый узел, везде это отмечаем и обновляем
    applyNode(g, m, cands[start_ind].p, r, PLACE);
    used[start_ind] = true;
    nodes.push_back(cands[start_ind].p);
    int k = cands[start_ind].region;
    markLinkedCandidates(m, cands, connected, cands[start_ind].p, r);
    resetNearbyCandidateGains(cands, gain_cache, cands[start_ind].p, r);
    //
    while (nodes.size() < n)
    {
        // Прирост каждого кандидата на этом шаге (-1 = не подходит)
        int best_gain = -1,
            best_ind = -1;
        // Прирост записываем в stepGain
        for (int i = 0; i < cands.size(); i++)
        {
            if (!connected[i])
                continue; // не в досягаемости - мимо
            if (used[i])
                continue; // уже использован - мимо
            if (cands[i].region != k)
                continue; // не в данном регионе - мимо
            if (gain_cache[i] < 0)
                gain_cache[i] = gainCoverageVirtually(g, m, cands[i].p, r);
            if (gain_cache[i] > best_gain)
            {
                best_gain = gain_cache[i];
                best_ind = i;
            }
        }
        if (best_gain < 1)
            break;
        applyNode(g, m, cands[best_ind].p, r, PLACE);
        used[best_ind] = true;
        nodes.push_back(cands[best_ind].p);
        markLinkedCandidates(m, cands, connected, cands[best_ind].p, r);
        resetNearbyCandidateGains(cands, gain_cache, cands[best_ind].p, r);
    }
    return nodes;
}
inline void simulateAnnealing(Grid& g, const Map& m, vector<Point>& nodes, double r, int region, int iterations, double starting_temp, double tempEnd, mt19937& rng)
{   // Улучшает расстановку методом имитации отжига с сохранением связности
    // Заранее делаем вектор соседей для каждого узла
    vector<vector<int>> graph_links = getGraphLinks(m, nodes, r);
    // "Температура", которая определяет, согласны мы на плохую перестановку или нет
    double t = starting_temp,
        cooling = pow(tempEnd / starting_temp, 1.0 / iterations);
    uniform_real_distribution<double> u01(0.0, 1.0);
    vector<Point> best = nodes;
    int best_cover = g.covered_cells_count;
    // Выбор случайных чисел
    uniform_int_distribution<int> pick_node(0, (int)nodes.size() - 1);
    uniform_real_distribution<double> shift(-r / 2, r / 2);
    // Сохраняем списки клеток
    vector<vector<pair<int, int>>> all_nodes_cells(nodes.size()); // Для каждого узла храним индексы покрытых им клеток в текущей позиции
    // Заранее резервируем память для проверок связности
    vector<char> visited(nodes.size());
    vector<int> node_inds(nodes.size());

    for (int i = 0; i < iterations; i++)
    {
        int k = pick_node(rng);
        Point old = nodes[k];
        Point p = { old.x + shift(rng), old.y + shift(rng) };
        if (!isNodePositionValid(m, g, p, r, region))
        {
            t *= cooling;
            continue;
        }
        nodes[k] = p;
        //
        vector<int> node_links;
        for (int j = 0; j < nodes.size(); j++)
        {
            if (j == k)
                continue;
            if (isPointsLinked(m, p, nodes[j], r))
                node_links.push_back(j);
        }
        bool is_connection_lost = false;
        for (int j = 0; j < graph_links[k].size(); j++)
        {
            if (find(node_links.begin(), node_links.end(), graph_links[k][j]) == node_links.end())
            {
                is_connection_lost = true;
                break;
            }
        }
        vector<int> k_prev_links = graph_links[k];
        updateNodeLinks(graph_links, node_links, k);
        // После потери прежней связи проверяем, остался ли граф связным
        if (is_connection_lost && !isGraphConnected(graph_links, visited, node_inds))
        {
            updateNodeLinks(graph_links, k_prev_links, k);
            nodes[k] = old;
            t *= cooling;
            continue;
        }
        //
        int before = g.covered_cells_count;
        if (all_nodes_cells[k].empty())
        {   // Мы до этого эту клетку не двигали - не храним еще покрытые узлы, сохраняем
            all_nodes_cells[k] = applyNode(g, m, old, r, REMOVE);
        }
        else
        {
            reapplyNode(g, all_nodes_cells[k], REMOVE);
        }
        vector<pair<int, int>> placed_node_cells = applyNode(g, m, p, r, PLACE);
        int delta = g.covered_cells_count - before;
        // Проверяем, принимать изменение узла или нет
        if (delta < 0 && u01(rng) >= exp(delta / t))
        {   // При отклонении ухудшающего хода восстанавливаем покрытие, позицию и связи
            reapplyNode(g, placed_node_cells, REMOVE);
            reapplyNode(g, all_nodes_cells[k], PLACE);
            nodes[k] = old;
            updateNodeLinks(graph_links, k_prev_links, k);
        }
        else
        {
            all_nodes_cells[k].swap(placed_node_cells);
            if (g.covered_cells_count > best_cover)
            {
                best_cover = g.covered_cells_count;
                best = nodes;
            }
        }
        t *= cooling;
    }
    // Возвращаем лучшую найденную расстановку и соответствующее ей покрытие
    if (g.covered_cells_count < best_cover)
    {
        int j = nodes.size();
        for (int i = 0; i < j; i++)
        {
            applyNode(g, m, nodes[i], r, REMOVE);
        }
        for (int i = 0; i < j; i++)
        {
            applyNode(g, m, best[i], r, PLACE);
        }
        nodes = best;
    }
}
//