#pragma once
#include <string>
using namespace std;
// Коды завершения программы для разных исходов запуска
enum ProgramResponse
{
    SUCCESSFULLY_COMPLETE,
    PARTIALLY_PLACED,
    NO_SPACE_AVAILABLE,
    PARAMS_READING_ERROR,
    FOLDER_CREATION_ERROR,
    INCORRECTLY_ENTERED_PARAMS_ERROR,
    MAP_MISSING_ERROR,
    MAP_READING_ERROR,
    SAVE_FILE_OPENING_ERROR,
    SVG_FILE_OPENING_ERROR,
    BMP_FILE_OPENING_ERROR
};
// Исходные параметры карты, размещения и режима запуска
struct RequiredValues
{
    string mode = "series";
    string map_file = "";
    double diameter = 200.0;
    int obst_num = 30;
    double min_w = 10.0;
    double max_w = 40.0;
    double min_h = 2.0;
    double max_h = 6.0;
    int n = 70;
    double r = 15.0;
    double cells_per_r = 15.0;
    int iterations_per_node = 4000;
    unsigned int seed_alg = 1;
    int runs = 10;
    unsigned int map_seed = 1;
};