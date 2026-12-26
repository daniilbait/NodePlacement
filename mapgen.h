#pragma once
#include <cmath>
#include <numbers>
#include <random>
#include "geometry.h"
#include "map.h"
using namespace std;
//
inline Map makeRandomMap(double diameter, int rect_number, unsigned int seed,
	double min_width, double max_width, double min_height, double max_height)
{   // Создаёт круглую карту со случайными прямоугольными препятствиями
	if (!isfinite(diameter))
	{
		throw invalid_argument("Выбрано неверное значение диаметра карты (бесконечное или неопределенное число)!");
	}
	if (diameter < 1.0 || diameter > 1e6)
	{
		throw invalid_argument("Выбрано неверное значение диаметра карты (меньше 1 или больше 1 000 000)!");
	}
	if (rect_number < 0)
	{
		throw invalid_argument("Выбрано неверное количество препятствий (отрицательное число)!");
	}
	if (min_width <= 0.0 || !isfinite(min_width))
	{
		throw invalid_argument("Выбрано неверное значение минимальной ширины препятствий (неположительное, бесконечное или неопределенное число)!");
	}
	if (max_width <= 0.0 || !isfinite(max_width))
	{
		throw invalid_argument("Выбрано неверное значение максимальной ширины препятствий (неположительное, бесконечное или неопределенное число)!");
	}
	if (min_height <= 0.0 || !isfinite(min_height))
	{
		throw invalid_argument("Выбрано неверное значение минимальной высоты препятствий (неположительное, бесконечное или неопределенное число)!");
	}
	if (max_height <= 0.0 || !isfinite(max_height))
	{
		throw invalid_argument("Выбрано неверное значение максимальной высоты препятствий (неположительное, бесконечное или неопределенное число)!");
	}
	if (min_width > max_width)
	{
		throw invalid_argument("Выбрано неверное значение ширины препятствий (минимальная ширина не может быть больше максимальной)!");
	}
	if (min_height > max_height)
	{
		throw invalid_argument("Выбрано неверное значение высоты препятствий (минимальная высота не может быть больше максимальной)!");
	}
	Map m_tmp;
	m_tmp.diameter = diameter;
	double R = diameter / 2.0;
	mt19937 rng(seed);
	uniform_real_distribution<double> u01(0.0, 1.0);
	uniform_real_distribution<double> width_dist(min_width, max_width);
	uniform_real_distribution<double> height_dist(min_height, max_height);
	uniform_real_distribution<double> ang(0.0, 180.0);
	for (int i = 0; i < rect_number; i++)
	{
		double rho = R * sqrt(u01(rng)),
			phi = 2 * numbers::pi * u01(rng);
		double cx = rho * cos(phi),
			cy = rho * sin(phi);
		m_tmp.obstacles.push_back(makeRect(cx, cy, width_dist(rng), height_dist(rng), ang(rng)));
	}
	return m_tmp;
}
//