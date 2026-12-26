#pragma once
#include <vector>
#include <string>
#include <fstream>
#include "geometry.h"
#include "map.h"
#include "coverage.h"
using namespace std;
// Рисует карту, покрытие и узлы. Для пустой карты: свежая сетка и пустой список узлов.
inline bool drawMapSvg(const Map& m, const Grid& g, const vector<Point>& nodes, const string& path)
{   // Сохраняет карту с препятствиями, покрытием и узлами в формате SVG
    double R = m.diameter / 2.0,
        S = g.size * g.h,          // сторона квадрата сетки на карте
        W = R / 200.0;             // толщина линий
    int px = IMAGE_SIZE;         // сторона картинки в пикселях
    ofstream out(path);
    if (!out)
        return false;

    out << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << px << "\" height=\"" << px << "\" "
        << "viewBox=\"" << -R << " " << R - S << " " << S << " " << S << "\">\n";
    out << "<g transform=\"scale(1,-1)\">\n";

    // круг D
    out << "<circle cx=\"0\" cy=\"0\" r=\"" << R
        << "\" shape-rendering=\"crispEdges\" fill=\"white\" stroke=\"black\" stroke-width=\"" << W << "\"/>\n";

    // покрытие: по столбцам i, подряд идущие покрытые клетки — одной полосой
    for (int i = 0; i < g.size; i++)
    {
        int j = 0;
        // Объединяем соседние покрытые клетки строки в один отрезок для отрисовки
        while (j < g.size)
        {
            if (g.cells[i * g.size + j].times_covered == 0) { j++; continue; }
            int start = j;
            while (j < g.size && g.cells[i * g.size + j].times_covered > 0)
                j++;
            out << "<rect x=\"" << -R + i * g.h << "\" y=\"" << -R + start * g.h
                << "\" width=\"" << g.h << "\" height=\"" << (j - start) * g.h
                << "\" shape-rendering=\"crispEdges\" fill=\"lightblue\"/>\n";
        }
    }

    // препятствия
    for (const Rect& rc : m.obstacles)
    {
        out << "<polygon points=\"";
        for (int k = 0; k < 4; k++)
            out << rc.corners[k].x << "," << rc.corners[k].y << " ";
        out << "\" shape-rendering=\"crispEdges\" fill=\"gray\" stroke=\"black\" stroke-width=\"" << W << "\"/>\n";
    }

    // узлы
    for (const Point& p : nodes)
        out << "<circle cx=\"" << p.x << "\" cy=\"" << p.y << "\" r=\"" << 2.0 * S / px
        << "\" fill=\"red\"/>\n";

    out << "</g>\n</svg>\n";
    return (bool)out;
}
