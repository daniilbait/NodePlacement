#pragma once
#include <vector>
#include <cmath>
#include <string>
#include <fstream>
#include <cstdint>
#include "geometry.h"
#include "map.h"
#include "coverage.h"
using namespace std;
//
struct Color
{
	unsigned char r = 255;
	unsigned char g = 255;
	unsigned char b = 255;
};
struct BMPImage
{
	unsigned short side_length;
	// Цвета пикселей изображения, записанные по строкам
	vector<Color> img;
	BMPImage(unsigned short size)
	{
		side_length = size;
		img.resize(size*size);
	}
};
//
inline void writeInt32(ofstream& f, int32_t value)
{   // Записывает 32-битное целое число в файл
	f.write((const char*)&value, 4);
}
inline void writeInt16(ofstream& f, int16_t value)
{   // Записывает 16-битное целое число в файл
	f.write((const char*)&value, 2);
}
inline bool saveBMP(const BMPImage& image, const string& path)
{   // Сохраняет изображение в формате BMP
	ofstream f(path, ios::binary);
	if (!f)
		return false;
	//
	int padding = (4 - (image.side_length * 3) % 4) % 4;// нули в конце каждой строки
	int row_size = image.side_length * 3 + padding;		// длина строки в файле
	int pixels_size = row_size * image.side_length;
	// шапка файла (14 байт)
	f.write("BM", 2);
	writeInt32(f, 54 + pixels_size);  // размер файла
	writeInt32(f, 0);                // резерв
	writeInt32(f, 54);               // где начинаются пиксели
	// шапка картинки (40 байт)
	writeInt32(f, 40);               // длина этой шапки
	writeInt32(f, image.side_length);
	writeInt32(f, image.side_length);// > 0: строки снизу вверх
	writeInt16(f, 1);                // плоскости
	writeInt16(f, 24);               // бит на пиксель
	writeInt32(f, 0);                // без сжатия
	writeInt32(f, pixels_size);
	writeInt32(f, 0);                // разрешение по x
	writeInt32(f, 0);                // разрешение по y
	writeInt32(f, 0);                // цветов в палитре
	writeInt32(f, 0);                // важных цветов
	// пиксели: строки снизу вверх, в пикселе порядок синий, зелёный, красный
	const char zeros[3] = { 0, 0, 0 };
	for (int i = 0; i < image.side_length; i++)
	{
		for (int j = 0; j < image.side_length; j++)
		{
			const Color& c = image.img[i * image.side_length + j];
			char bgr[3] = { (char)c.b, (char)c.g, (char)c.r };
			f.write(bgr, 3);
		}
		f.write(zeros, padding);
	}
	return (bool)f;
}
//
inline void paintPixel(BMPImage& image, const short x, const short y, const Color& color)
{   // Задаёт цвет пикселя по его координатам
	if (x<0 || x >= image.side_length)
		return;
	if (y<0 || y >= image.side_length)
		return;
	image.img[y * image.side_length + x] = color;
}
inline bool drawMapBMP(const Map& m, const Grid& g, const vector<Point>& nodes, const string& save_path)
{   // Рисует карту с покрытием и узлами и сохраняет её в BMP
	const int img_size = IMAGE_SIZE;
	BMPImage image(img_size);
	for (int i = 0; i < img_size; i++)
	{
		for (int j = 0; j < img_size; j++)
		{
			const int ind_x = i * g.size / img_size,
				ind_y = j * g.size / img_size;
			const Cell& current_cell = g.cells[ind_x * g.size + ind_y];
			if (!current_cell.is_inside_D)
			{
				paintPixel(image, i, j, { 0, 0, 0 });
			}
			else if (!current_cell.is_coverable)
			{
				paintPixel(image, i, j, { 128, 128, 128 });
			}
			else if (current_cell.times_covered > 0)
			{	// Работает только для уже покрытой карты, на пустой не сработает
				paintPixel(image, i, j, { 0, 255, 255 });
			}
		}
	}
	// Зарисовка самих узлов
	const int k = 2;
	for (int i = 0; i < nodes.size(); i++)
	{
		double x = floor((nodes[i].x + g.R) * img_size / (g.h * g.size)),
			y = floor((nodes[i].y + g.R) * img_size / (g.h * g.size));
		for (int kx = x - k; kx <= x + k; kx++)
		{
			for (int ky = y - k; ky <= y + k; ky++)
			{
				int dx = kx - x,
					dy = ky - y;
				if (dx * dx + dy * dy <= k * k)
					paintPixel(image, kx, ky, { 255, 0, 0 });
			}
		}
	}
	return saveBMP(image, save_path);
}
//