#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif // _CRT_SECURE_NO_WARNINGS

#pragma once

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "TGAImage.h"

TGAImage::TGAImage()
	: m_pImage(nullptr)
	, m_width(0)
	, m_height(0)
{
}

TGAImage::~TGAImage()
{
	if (m_pImage)
	{
		delete[] m_pImage;
		m_pImage = nullptr;
	}
}

bool TGAImage::LoadTGA(const char * filename)
{
	FILE* stream = fopen(filename, "rb");

	if (!stream)
	{
		return false;
	}

	TGAHeader header;
	fread(&header, sizeof(TGAHeader), 1, stream);

	const size_t tempSize = header.Width * header.Height * 3;
	unsigned char* temp = new unsigned char[tempSize];
	fread(temp, tempSize, 1, stream);

	m_pImage = new char[header.Width * header.Height * 4];

	int16_t widthByte = header.Width * 4;
	int16_t line = header.Height;

	for (size_t y = 0; y < header.Height; ++y)
	{
		--line;

		for (size_t x = 0; x < header.Width; ++x)
		{
			m_pImage[line * widthByte + x * 4 + 0] = temp[y * header.Width * 3 + x * 3 + 0];
			m_pImage[line * widthByte + x * 4 + 1] = temp[y * header.Width * 3 + x * 3 + 1];
			m_pImage[line * widthByte + x * 4 + 2] = temp[y * header.Width * 3 + x * 3 + 2];
			m_pImage[line * widthByte + x * 4 + 3] = (char)255;
		}
	}

	delete[] temp;

	fclose(stream);

	m_width = header.Width;
	m_height = header.Height;

	return true;
}

const char * TGAImage::GetImage() const
{
	return m_pImage;;
}

uint16_t TGAImage::GetWidth() const
{
	return m_width;
}

uint16_t TGAImage::GetHeight() const
{
	return m_height;
}

uint32_t TGAImage::GetPixel(uint32_t x, uint32_t y) const
{
	uint32_t color = *(uint32_t*)(m_pImage + (m_width * y + x) * 4);
	return color;
}

bool Write24BitsTGAImage(const char * filename, const char * pixels, const uint16_t width, const uint16_t height)
{
	TGAHeader header;
	header.IDLength = 0;
	header.ColorMapType = 0;
	header.ImageType = 2;
	header.ColorMapFirst = 0;
	header.ColorMapLength = 0;
	header.ColorMapBits = 0;
	header.XOrigin = 0;
	header.YOrigin = 0;
	header.Width = width;
	header.Height = height;
	header.Bits = 24;
	header.Descriptor = 0;

	unsigned char* temp = (unsigned char*)malloc(width * height * 3);

	int16_t line = height;
	for (int16_t y = 0; y < height; ++y)
	{
		--line;
		for (int16_t x = 0; x < width; ++x)
		{
			temp[y * (width * 3) + (x * 3) + 0] = pixels[line * (width * 4) + (x * 4) + 0];
			temp[y * (width * 3) + (x * 3) + 1] = pixels[line * (width * 4) + (x * 4) + 1];
			temp[y * (width * 3) + (x * 3) + 2] = pixels[line * (width * 4) + (x * 4) + 2];
		}
	}

	FILE* file = fopen(filename, "w");
	if (file == nullptr)
	{
		return false;
	}

	fwrite(&header, sizeof(header), 1, file);
	fwrite(temp, width * height * 3, 1, file);

	fclose(file);
	free(temp);
	return true;
}

struct Rect
{
	unsigned int Left;
	unsigned int Top;
	unsigned int Right;
	unsigned int Bottom;
};

bool ExportSpriteListFromTGA(const char* filename, char** ppOutSprite, const size_t numSprite, const size_t spriteSize)
{
	assert( filename != nullptr );
	assert( ppOutSprite != nullptr );
	
	const size_t PIXEL_SIZE = 4;
	const size_t RGB_SIZE = 3;

	FILE* file = nullptr;
	if ( fopen_s( &file, filename, "rb" ) != 0 )
	{
		ppOutSprite = nullptr;
		return false;
	}

	TGAHeader header;
	fread( &header, sizeof( TGAHeader ), 1, file );

	const size_t TOTAL_WIDTH = spriteSize * numSprite;
	const size_t TEMP_SIZE = TOTAL_WIDTH * RGB_SIZE * spriteSize;

	char* pTemp = ( char* )malloc( TEMP_SIZE * sizeof( char ) );
	fread( pTemp, TEMP_SIZE, 1, file );

	Rect imgBound = { 0, 0, (unsigned int)spriteSize, (unsigned int)spriteSize };

	for ( size_t i = 0; i < numSprite; ++i )
	{
		ppOutSprite[ i ] = ( char* )malloc( spriteSize * spriteSize * PIXEL_SIZE );
		char* srcPtr = pTemp + spriteSize * i * RGB_SIZE;
		char* destPtr = ppOutSprite[ i ];

		for (size_t y = imgBound.Top; y < imgBound.Bottom; ++y)
		{
			for (size_t x = imgBound.Left; x < imgBound.Right; ++x)
			{
				*destPtr++ = *srcPtr++;
				*destPtr++ = *srcPtr++;
				*destPtr++ = *srcPtr++;
				*destPtr++ = (char)255;
			}

			srcPtr += TOTAL_WIDTH * RGB_SIZE;
			srcPtr -= spriteSize * RGB_SIZE;
		}
	}

	free( pTemp );
	fclose( file );
	return true;
}