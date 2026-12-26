#pragma once
#include <vector>
#include <string>
#include <fstream>
#include <iomanip>
#include <sstream>
#include "geometry.h"
using namespace std;
//
struct Map
{   // Карта: круглая область диаметра diameter с центром в (0, 0) и прямоугольные препятствия на ней
    double diameter = 0;
    vector<Rect> obstacles = {};
};
//
inline bool saveMap(const Map& m, const string& path)
{   // Записать карту m в текстовый файл path (долден быть указан путь до файла и файл с расширением txt, желательно)
    ofstream output_file(path);
    if (!output_file)
        return false;
    output_file << setprecision(10);
    output_file << "# MAP DESCRIPTION\n";
    output_file << "DIAMETER " << m.diameter << "\n";
    for (const Rect& obst : m.obstacles)
        output_file << "RECT " << obst.center.x << ' ' << obst.center.y << ' '
        << obst.width << ' ' << obst.height << ' ' << obst.angle_degree << '\n';
    output_file.close();
    return (bool)output_file;
}
inline bool loadMap(Map& m, const string& path)
{   // Прочитать карту из текстового файла path (формат path как и в предыдущей функции) в m
    ifstream input_file(path);
    if (!input_file)
        return false;
    m.obstacles.clear();
    m.diameter = -1;
    string line, word;
    while (getline(input_file, line))
    {
        stringstream ss;
        ss << line;
        if (!(ss >> word)) continue;
        if (word[0] == '#')
            continue;
        else if (word == "DIAMETER")
        {
            if (!(ss >> m.diameter)) return false;
        }
        else if (word == "RECT")
        {
            double x, y, width, height, angle_degree;
            if (!(ss >> x >> y >> width >> height >> angle_degree))
                return false;
            m.obstacles.push_back(makeRect(x, y, width, height, angle_degree));
        }
        else
            return false;
    }
    input_file.close();
    return m.diameter > 0;
}
//