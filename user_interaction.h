#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <filesystem>
#include <fstream>
#include <cmath>
#include <sstream>
#include <string>
#include "mapgen.h"
#include "svg.h"
#include "bmp.h"
#include "nodes_placement.h"
#include "user_data_structs.h"
using namespace std;
//
string formatNumberForCSV(double number)
{   // Преобразует число в строку для CSV, заменяет десятичную точку запятой
    ostringstream oss;
    oss << number;
    string st = oss.str();
    auto place = st.find('.');
    if (place == string::npos) return st;
    st[place] = ',';
    return st;
}
inline filesystem::path getExeFolder()
{   // Возвращает путь к папке программы
    wchar_t buf[MAX_PATH];
    GetModuleFileNameW(nullptr, buf, MAX_PATH);   // полный путь к .exe
    return filesystem::path(buf).parent_path();   // отрезаем имя файла
}
inline bool ensureDataFolders(const filesystem::path& base)
{   // Создаёт папки, необходимые для работы с файлами программы, если их еще нет
    error_code ec;
    filesystem::create_directories(base / "data" / "maps", ec);
    if (ec) return false;
    filesystem::create_directories(base / "data" / "results", ec);
    return !ec;
}
inline string getResultFileBaseName(const string& map_name, const NodesPlacementParams& params)
{   // Формирует имя файла результатов (без расширения) по карте и параметрам размещения
    ostringstream form_save_file_name;
	form_save_file_name << map_name << "_n" << params.n << "_r" << params.r << "_s" << params.seed;
    return form_save_file_name.str();
}
inline bool savePlacementReport(const filesystem::path& save_path, const string& map_name, const RequiredValues& req_vals,
    const NodesPlacementParams& params, const NodesPlacementResult& result)
{   // Записывает текстовый отчёт о расстановке
    ofstream txt_file(save_path);
    if (!txt_file)
        return false;
    // Карта
    txt_file << "Карта\n";
    if (req_vals.map_file == "")
    {
        txt_file << "    Источник:               сгенерирована, seed " << req_vals.map_seed << '\n';
        txt_file << "    Диаметр карты:          " << req_vals.diameter << " у.е.\n";
        txt_file << "    Число препятствий:      " << req_vals.obst_num << '\n';
        txt_file << "    Ширина препятствий:     от " << req_vals.min_w << " до " << req_vals.max_w << " у.е.\n";
        txt_file << "    Высота препятствий:     от " << req_vals.min_h << " до " << req_vals.max_h << " у.е.\n";
    }
    else
    {
        txt_file << "    Источник:               файл " << req_vals.map_file << '\n';
    }
    txt_file << "    Имя:                    " << map_name << '\n';
    txt_file << '\n';
    // Параметры расчёта
    txt_file << "Параметры расчёта\n";
    txt_file << "    Число узлов n:          " << params.n << '\n';
    txt_file << "    Радиус связи r:         " << params.r << " у.е.\n";
    txt_file << "    Клеток на радиус:       " << req_vals.cells_per_r << '\n';
    txt_file << "    Размер клетки h:        " << params.h << " у.е.\n";
    txt_file << "    Итераций отжига:        " << params.iterations << '\n';
    txt_file << "    seed алгоритма:         " << params.seed << '\n';
    txt_file << '\n';
    // Результат
    txt_file << "Результат\n";
    vector<ResultField> fields = result.describeResultFields();
    for (int i = 0; i < fields.size(); i++)
    {
        txt_file << "    " << fields[i].description << ": " << fields[i].value << ' ' << fields[i].measurement_unit << '\n';
    }
    txt_file << '\n';
    // Координаты узлов
    txt_file << "Координаты узлов (x y)\n";
    for (int i = 0; i < result.nodes.size(); i++)
    {
        txt_file << "    " << result.nodes[i].x << ' ' << result.nodes[i].y << '\n';
    }
    return (bool)txt_file;
}
//
inline ProgramResponse runSingle(const RequiredValues& req_vals)
{   // Выполняет размещение на одной карте и сохраняет результаты
    filesystem::path starting_folder = getExeFolder(); 
    // Не удалось создать или получить доступ к папкам с сохраненными картами и результатами
    if (!ensureDataFolders(starting_folder))
    {
        cout << "Не удалось создать папки data/maps и data/results рядом с программой: " << starting_folder.string() << '\n';
        return FOLDER_CREATION_ERROR;
    }
    Map m;
    string map_name;
    if (req_vals.map_file == "")
    {   // Запустить случайный генератор карт
        try
        {
            m = makeRandomMap(req_vals.diameter, req_vals.obst_num, req_vals.map_seed, req_vals.min_w, req_vals.max_w, req_vals.min_h, req_vals.max_h);
            map_name = "random_map_obstacles" + to_string(req_vals.obst_num) + "_seed" + to_string(req_vals.map_seed);
            filesystem::path map_save_txt = starting_folder / "data" / "maps" / (map_name + ".txt"),
                map_save_svg = starting_folder / "data" / "maps" / (map_name + ".svg"),
                map_save_bmp = starting_folder / "data" / "maps" / (map_name + ".bmp");
            Grid empty_grid = buildGrid(m, req_vals.r/req_vals.cells_per_r);
            bool is_map_saved = saveMap(m, map_save_txt.string()) && drawMapSvg(m, empty_grid, {}, map_save_svg.string()) && drawMapBMP(m, empty_grid, {}, map_save_bmp.string());
            if (!is_map_saved)
            {
                cout << "Не удалось сохранить карту: " << map_save_txt.string() << '\n';
                return SAVE_FILE_OPENING_ERROR;
            }
        }
        catch (const invalid_argument& e)
        {
            cout << "Введены неверные аргументы: " << e.what() << '\n';
            return PARAMS_READING_ERROR;
        }
    }
    else
    {   // Возможно, должно быть какое-то оповещение, что при введенной карте некоторые параметры бесполезно вводить... Но не обязательно
        filesystem::path read_file = req_vals.map_file;
        // Указанной карты не существует
        if (!filesystem::exists(read_file))
        {
            cout << "Файл карты не найден: " << req_vals.map_file << '\n';
            return MAP_MISSING_ERROR;
        }
        // Открытие карты. Если не удалось прочесть файл или формат карты неверный, то ошибка
        if (!loadMap(m, (read_file).string()))
        {
            cout << "Не удалось прочитать карту (файл не открывается или неверный формат): " << req_vals.map_file << '\n';
            return MAP_READING_ERROR;
        }
        map_name = filesystem::path(req_vals.map_file).stem().string();
    }
    filesystem::path save_folder = starting_folder / "data" / "results";
    // Заполнение параметров и расстановка узлов
    NodesPlacementParams params = getNodesPlacementParams(req_vals);
    NodesPlacementResult result;
    try
    {
        result = placeNodes(m, params);
    }
    catch (const invalid_argument& e)
    {
        cout << "Введены неверные аргументы: " << e.what() << '\n';
        return PARAMS_READING_ERROR;
    }
    // Вызвали функцию расстановки узлов, но она вернула 0 координат (ни один узел не поставлен - не ошибка, места нет)
    if (result.nodes.size()==0)
    {
        cout << "Ни один узел не поставлен: на карте нет места для узла\n";
        return NO_SPACE_AVAILABLE;
    }
    // Сохранение результатов и создание изображений
    string file_name = getResultFileBaseName(map_name, params);
    string txt_name = file_name + ".txt",
        svg_name = file_name + ".svg",
        bmp_name = file_name + ".bmp";
    // Не удалось сохранить txt файл с описанием результата
    if (!savePlacementReport(save_folder / txt_name, map_name, req_vals, params, result))
    {
        cout << "Не удалось записать файл результата: " << (save_folder / txt_name).string() << '\n';
        return SAVE_FILE_OPENING_ERROR;
    }
    // Не удалось сохранить svg изображение полученного результата
    if (!drawMapSvg(m, result.grid, result.nodes, (save_folder / svg_name).string()))
    {
        cout << "Не удалось записать изображение: " << (save_folder / svg_name).string() << '\n';
        return SVG_FILE_OPENING_ERROR;
    }
    // Не удалось сохранить bmp изображение полученного результата
    if (!drawMapBMP(m, result.grid, result.nodes, (save_folder / bmp_name).string()))
    {
        cout << "Не удалось записать изображение: " << (save_folder / bmp_name).string() << '\n';
        return BMP_FILE_OPENING_ERROR;
    }
    cout << "Результаты записаны в " << save_folder.string() << ", файлы " << file_name << ".txt/.svg/.bmp\n";
    cout << "Процент покрытия D: " << result.percent_of_D << " %\n";
    // Программа завершилась успешно, часть узлов не было расставлено из-за полной заполненности сегмента
    // или узлы были убраны, т.к. не давали никакого покрытия
    if (result.nodes.size() != params.n)
    {
        cout << "Поставлено " << result.nodes.size() << " узлов из " << params.n << ": остальные не дают покрытия или для них нет места\n";
        return PARTIALLY_PLACED;
    }
    // Программа завершилась без видимых проблем
    cout << "Поставлены все " << params.n << " узлов\n";
    return SUCCESSFULLY_COMPLETE;
}
inline int runSeries(const RequiredValues& req_vals)
{   // Выполняет серию размещений на сгенерированных картах с последовательными seed и сохраняет статистику
    if (req_vals.runs < 1)
    {
        cout << "Число запусков в серии должно быть не меньше 1!\n";
        return INCORRECTLY_ENTERED_PARAMS_ERROR;
    }
    NodesPlacementParams params = getNodesPlacementParams(req_vals);
    NodesPlacementResult empty_result;
    vector<ResultField> empty_fields = empty_result.describeResultFields();
    const int M = req_vals.runs; // Число испытаний
    // Переменные для результатов серии
    vector<double> average_values(empty_fields.size(), 0),
        min_values(empty_fields.size(), INFINITY),
        max_values(empty_fields.size(), -INFINITY),
        std_deviation(empty_fields.size(), 0);
    vector<vector<double>> M_results; // Строка хранит показатели одного запуска в порядке их вывода
    //
    filesystem::path starting_folder = getExeFolder();
    if (!ensureDataFolders(starting_folder))
    {
        cout << "Не удалось открыть/создать папку для записи результатов серии\n";
        return FOLDER_CREATION_ERROR;
    }
    string file_runs,
        file_result;
    ostringstream name_stream;
    name_stream << "series_n" << params.n << "_r" << params.r << "_M" << M << "_runs.csv";
    file_runs = name_stream.str();
    name_stream.str("");
    name_stream << "series_n" << params.n << "_r" << params.r << "_M" << M << "_result.txt";
    file_result = name_stream.str();
    //
    ofstream series_runs((starting_folder / "data" / "results" / file_runs).string());
    if (!series_runs)
    {
        cout << "Не удалось открыть файл для записи подробных результатов каждой итерации серии\n";
        return SAVE_FILE_OPENING_ERROR;
    }
    //
    series_runs << "seed";
    for (int i = 0; i < empty_fields.size(); i++)
    {
        series_runs << ";" << empty_fields[i].description << " (" << empty_fields[i].measurement_unit << ")";
    }
    series_runs << '\n';
    // Непосредственно сами серии запусков
    for (unsigned int seed = req_vals.map_seed; seed < req_vals.map_seed + M; seed++)
    {
        Map m;
        try
        {
            m = makeRandomMap(req_vals.diameter, req_vals.obst_num, seed, req_vals.min_w, req_vals.max_w, req_vals.min_h, req_vals.max_h);
        }
        catch (const invalid_argument& e)
        {
            cout << "Введены неверные аргументы: " << e.what() << '\n';
            return PARAMS_READING_ERROR;
        }
        NodesPlacementResult result;
        try
        {
            result = placeNodes(m, params);
        }
        catch (const invalid_argument& e)
        {
            cout << "Введены неверные аргументы: " << e.what() << '\n';
            return PARAMS_READING_ERROR;
        }
        // Сохранение и описание полученных результатов
        vector<ResultField> fields = result.describeResultFields();
        M_results.push_back({});
        series_runs << seed;
        for (int i = 0; i < fields.size(); i++)
        {
            series_runs << ";" << formatNumberForCSV(fields[i].value);
            // Для отклонения
            M_results.back().push_back(fields[i].value);
            // Среднее
            average_values[i] += fields[i].value;
            // Мин
            if (min_values[i] > fields[i].value)
                min_values[i] = fields[i].value;
            // Макс
            if (max_values[i] < fields[i].value)
                max_values[i] = fields[i].value;
        }
        series_runs << '\n';
        series_runs.flush();
        if (seed % 5 == 0) cout << "Passed seed=" << seed << "\n"; // Если нужен какой-то показатель прогресса работы
    }
    // Получение кратких результатов
    for (int i = 0; i < average_values.size(); i++)
    {
        average_values[i] /= M;
    }
    for (int i = 0; i < M_results.size(); i++)
    {
        for (int j = 0; j < M_results[i].size(); j++)
        {
            std_deviation[j] += pow(M_results[i][j] - average_values[j], 2);
        }
    }
    for (int i = 0; i < average_values.size(); i++)
    {
        std_deviation[i] /= M;
        std_deviation[i] = sqrt(std_deviation[i]);
    }
    ofstream series_result((starting_folder / "data" / "results" / file_result).string());
    if (!series_result)
    {
        cout << "Не удалось открыть файл для записи кратких результатов серии\n";
        return SAVE_FILE_OPENING_ERROR;
    }
    // Параметры серии в кратких результатах
    series_result << "Параметры серии\n";
    series_result << "    Диаметр карты:          " << req_vals.diameter << " у.е.\n";
    series_result << "    Число препятствий:      " << req_vals.obst_num << '\n';
    series_result << "    Ширина препятствий:     от " << req_vals.min_w << " до " << req_vals.max_w << " у.е.\n";
    series_result << "    Высота препятствий:     от " << req_vals.min_h << " до " << req_vals.max_h << " у.е.\n";
    series_result << "    Число узлов n:          " << params.n << '\n';
    series_result << "    Радиус связи r:         " << params.r << " у.е.\n";
    series_result << "    Размер клетки h:        " << params.h << " у.е.\n";
    series_result << "    Итераций отжига:        " << params.iterations << '\n';
    series_result << "    seed алгоритма:         " << params.seed << '\n';
    series_result << "    seed карт:              от " << req_vals.map_seed << " до " << req_vals.map_seed + M - 1 << '\n';
    series_result << "    Число запусков M:       " << M << '\n';
    series_result << '\n';
    // Статистика по каждой величине
    series_result << "Статистика по " << M << " запускам\n\n";
    for (int i = 0; i < empty_fields.size(); i++)
    {
        series_result << empty_fields[i].description << " (" << empty_fields[i].measurement_unit << "):\n";
        series_result << "    среднее:   " << average_values[i] << '\n';
        series_result << "    минимум:   " << min_values[i] << '\n';
        series_result << "    максимум:  " << max_values[i] << '\n';
        series_result << "    ст. откл.: " << std_deviation[i] << '\n';
        series_result << '\n';
    }
    cout << "Серия завершена. Результаты записаны в папку data/results\n";
    return SUCCESSFULLY_COMPLETE;
}
//