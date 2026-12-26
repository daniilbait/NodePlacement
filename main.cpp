#include <iostream>
#include <string>
#include <stdexcept>
#ifndef NOMINMAX
#define NOMINMAX    // Для спасения min/max от windows.h
#endif
#include <windows.h>// Для вывода кирилицы
#include "user_data_structs.h"
#include "user_interaction.h"
using namespace std;
//
inline string getParamsHelpText()
{   // Формирует справку по параметрам запуска
    RequiredValues d; // значения по умолчанию
    ostringstream text;
    text << "Доступные параметры (имя=значение, в скобках синонимы, после двоеточия значение по умолчанию):\n"
        << "    mode                                режим: series (серия) или single (одиночный запуск): " << d.mode << '\n'
        << "    map_file (map, map_path)            файл карты в data/maps, только для single: не задан, карта генерируется\n"
        << "    diameter (d)                        диаметр карты: " << d.diameter << '\n'
        << "    obstacles (rects)                   число препятствий: " << d.obst_num << '\n'
        << "    min_w (min_width)                   минимальная ширина препятствия: " << d.min_w << '\n'
        << "    max_w (max_width)                   максимальная ширина препятствия: " << d.max_w << '\n'
        << "    min_h (min_height)                  минимальная высота препятствия: " << d.min_h << '\n'
        << "    max_h (max_height)                  максимальная высота препятствия: " << d.max_h << '\n'
        << "    n                                   число узлов: " << d.n << '\n'
        << "    r                                   радиус связи: " << d.r << '\n'
        << "    cells_per_r (grid_per_r)            клеток сетки на радиус: " << d.cells_per_r << '\n'
        << "    iterations_per_node (iter_per_node) итераций отжига на узел: " << d.iterations_per_node << '\n'
        << "    seed_alg                            seed алгоритма: " << d.seed_alg << '\n'
        << "    runs (series)                       число запусков в серии: " << d.runs << '\n'
        << "    map_seed                            seed карты (в серии — первой карты): " << d.map_seed << '\n';
    return text.str();
}
inline double parseDouble(const string& value, const string& what)
{   // Читает вещественное число из строки параметра
    size_t tail = 0;
    double result;
    try
    {
        result = stod(value, &tail);
    }
    catch (const invalid_argument&)
    {
        throw invalid_argument("Введено не численное значение параметра \"" + what + "\": " + value);
    }
    catch (const out_of_range&)
    {
        throw invalid_argument("Значение параметра \"" + what + "\" вне допустимого диапазона: " + value);
    }
    if (tail != value.size())
        throw invalid_argument("Неправильно введено значение параметра \"" + what + "\": " + value);
    return result;
}
inline int parseInt(const string& value, const string& what)
{   // Читает целое число из строки параметра
    size_t tail = 0;
    int result;
    try
    {
        result = stoi(value, &tail);
    }
    catch (const invalid_argument&)
    {
        throw invalid_argument("Введено не численное значение параметра \"" + what + "\": " + value);
    }
    catch (const out_of_range&)
    {
        throw invalid_argument("Значение параметра \"" + what + "\" вне допустимого диапазона: " + value);
    }
    if (tail != value.size())
        throw invalid_argument("Неправильно введено значение параметра \"" + what + "\": " + value);
    return result;
}
inline unsigned int parseUnsignedInt(const string& value, const string& what)
{   // Читает беззнаковое целое число из строки параметра (seed)
    if (value.find('-') != string::npos)
        throw invalid_argument("Значение параметра \"" + what + "\" не может быть отрицательным: " + value);
    size_t tail = 0;
    unsigned long result;
    try
    {
        result = stoul(value, &tail);
    }
    catch (const invalid_argument&)
    {
        throw invalid_argument("Введено не численное значение параметра \"" + what + "\": " + value);
    }
    catch (const out_of_range&)
    {
        throw invalid_argument("Значение параметра \"" + what + "\" вне допустимого диапазона: " + value);
    }
    if (tail != value.size())
        throw invalid_argument("Неправильно введено значение параметра \"" + what + "\": " + value);
    if (result > numeric_limits<unsigned int>::max())
        throw invalid_argument("Значение параметра \"" + what + "\" вне допустимого диапазона: " + value);
    return (unsigned int)result;
}
inline void setParamByName(RequiredValues& req_vals, const string& name, const string& value)
{   // Ищем в req_vals поле с нужным именем в и записывает в него значение
    if (name == "mode")
    {
        if (value == "single" || value == "series")
            req_vals.mode = value;
        else
            throw invalid_argument("Выбран неизвестный режим для запуска программы: " + value + ", допустимы series и single");
    }
    else if (name == "map_file" || name == "map" || name == "map_path")
    {
        filesystem::path file_path = value;
        if (!file_path.has_extension())
            file_path += ".txt";
        if (file_path.is_relative())
            file_path = getExeFolder() / "data" / "maps" / file_path;
        req_vals.map_file = file_path.string();
    }
    else if (name == "diameter" || name == "d")
        req_vals.diameter = parseDouble(value, "диаметр карты");
    else if (name == "obstacles" || name == "rects")
        req_vals.obst_num = parseInt(value, "число препятствий");
    else if (name == "min_w" || name == "min_width")
        req_vals.min_w = parseDouble(value, "минимальная ширина препятствия");
    else if (name == "max_w" || name == "max_width")
        req_vals.max_w = parseDouble(value, "максимальная ширина препятствия");
    else if (name == "min_h" || name == "min_height")
        req_vals.min_h = parseDouble(value, "минимальная высота препятствия");
    else if (name == "max_h" || name == "max_height")
        req_vals.max_h = parseDouble(value, "максимальная высота препятствия");
    else if (name == "n")
        req_vals.n = parseInt(value, "число узлов");
    else if (name == "r")
        req_vals.r = parseDouble(value, "радиус связи");
    else if (name == "cells_per_r" || name == "grid_per_r")
        req_vals.cells_per_r = parseDouble(value, "клеток на радиус");
    else if (name == "iterations_per_node" || name == "iter_per_node")
        req_vals.iterations_per_node = parseInt(value, "итераций отжига на узел");
    else if (name == "seed_alg")
        req_vals.seed_alg = parseUnsignedInt(value, "seed алгоритма");
    else if (name == "runs" || name == "series")
        req_vals.runs = parseInt(value, "число запусков в серии");
    else if (name == "map_seed")
        req_vals.map_seed = parseUnsignedInt(value, "seed карты");
    else
        throw invalid_argument("Неизвестный параметр: " + name + "\n" + getParamsHelpText());
}
inline string trim(const string& line)
{   // Убирает пробельные символы по краям строки
    if (line.find_first_not_of(" \t\r") == string::npos)
        return "";
    int first = line.find_first_not_of(" \t\r"),
        last = line.find_last_not_of(" \t\r");
    return line.substr(first, last - first + 1);
}
inline void applyParamPair(RequiredValues& req_vals, const string& line)
{   // Разбирает строку с именем и значением параметра: имя=значение
    size_t eq_sign = line.find('=');
    if (eq_sign == string::npos)
        throw invalid_argument("Нет знака \"=\", ожидается запись имя=значение");
    string name = trim(line.substr(0, eq_sign));
    string value = trim(line.substr(eq_sign + 1));
    if (name == "")
        throw invalid_argument("Не указано имя параметра!");
    if (value == "")
        throw invalid_argument("Не указано значение параметра!");
    setParamByName(req_vals, name, value);
}
inline void readParamsFile(RequiredValues& req_vals, const string& path)
{   // Загружает параметры запуска из указанного текстового файла
    if (!filesystem::exists(path))
        throw invalid_argument("Файл параметров не существует: " + path);
    ifstream file(path);
    if (!file)
        throw runtime_error("Не удалось открыть файл параметров: " + path);
    int line_number = 0;
    string line,
        name,
        value;
    while (getline(file, line))
    {
        line_number++;
        if (line.find('#') != string::npos)
            line = line.substr(0, line.find('#'));
        line = trim(line);
        if (line == "")
            continue;
        string where = "Строка " + to_string(line_number) + " (" + line + "): ";
        try
        {
            applyParamPair(req_vals, line);
        }
        catch (const invalid_argument& e)
        {
            throw invalid_argument(where + e.what());
        }
    }
}
inline void readCommandLine(RequiredValues& req_vals, int arg_count, char* argv[])
{   // Читает аргументы командной строки, включая путь к файлу параметров, если он указан первым (после самой программы)
    int current_num = 1;
    if (arg_count == 1)
        return;
    string first_arg = argv[1];
    if (first_arg.find('=') == string::npos)
    {
        filesystem::path file_path = first_arg;
        if (file_path.is_relative())
            file_path = getExeFolder() / file_path;
        readParamsFile(req_vals, file_path.string());
        current_num++;
    }
    for (int i = current_num; i < arg_count; i++)
    {
        string equation = argv[i];
        string current_arg_description = "Аргумент " + to_string(i) + " (" + equation + "): ";
        try
        {
            applyParamPair(req_vals, equation);
        }
        catch (const invalid_argument& e)
        {
            throw invalid_argument(current_arg_description + e.what());
        }
    }
}
//
int main(int arg_count, char* argv[])
{ 
    SetConsoleOutputCP(1251);
    SetConsoleCP(1251);
    RequiredValues req_vals;
    try
    {
        readCommandLine(req_vals, arg_count, argv);
    }
    catch (const invalid_argument& e)
    {
        cout << e.what() << '\n';
        return PARAMS_READING_ERROR;
    }
    catch (const runtime_error& e)
    {
        cout << e.what() << '\n';
        return PARAMS_READING_ERROR;
    }
    if (req_vals.mode == "series")
        return runSeries(req_vals);
    else
        return runSingle(req_vals);
}
//