#include <stdio.h>
#define _USE_MATH_DEFINES
#include <math.h>
#include "TGAImage.h"

void printPixels(const unsigned char* pixels, const size_t width, const size_t height)
{
	const int* p = (const int*)pixels;
	for (size_t y = 0; y < height; ++y)
	{
		for (size_t x = 0; x < width; ++x)
		{
			unsigned int color = p[y * width + x];

			unsigned char b = ((unsigned char*)(&color))[0];
			unsigned char g = ((unsigned char*)(&color))[1];
			unsigned char r = ((unsigned char*)(&color))[2];

			printf("%2x ", (r + g + b) / 3);
		}

		printf("\n");
	}
}

void getRotatedPixels(unsigned char* dest, const unsigned char* src, const size_t width, const size_t height, const float radian)
{
	if (width != height)
	{
		return;
	}

	const size_t center_x = width / 2;
	const size_t center_y = height / 2;

	for (size_t y = 0; y < height; ++y)
	{
		for (size_t x = 0; x < width; ++x)
		{
			int radius_x = x - center_x;
			int radius_y = y - center_y;

			int rotated_x = center_x + radius_x * cosf(radian) - radius_y * sinf(radian);
			int rotated_y = center_y + radius_x * sinf(radian) + radius_y * cosf(radian);

			if (rotated_x >= 0 && rotated_x < width && rotated_y >= 0 || rotated_y < height)
			{
				dest[rotated_y * width + rotated_x] = src[y * width + x];
			}
		}
	}
}

int test_main(void)
{
	TGAImage* p_bombImage = new TGAImage;
	p_bombImage->LoadTGA("bombUp.tga");

	const size_t width = p_bombImage->GetWidth();
	const size_t height = p_bombImage->GetHeight();

	unsigned char* pixels = new unsigned char[width * height * 4];
	int* p = (int*)pixels;

	for (size_t i = 0; i < height; ++i)
	{
		for (size_t j = 0; j < width; ++j)
		{
			p[i * width + j] = p_bombImage->GetPixel(j, i);
		}
	}

	delete p_bombImage;

	printPixels(pixels, width, height);
	printf("\n\n");

	unsigned char* rotated = new unsigned char[width * height * 4];
	getRotatedPixels(rotated, pixels, width, height, M_PI / 3.0f);

	printPixels(rotated, width, height);

	delete pixels;
	delete rotated;

	return 0;
}