#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif // _CRT_SECURE_NO_WARNINGS

#pragma once

#include <stdio.h>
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

bool TGAImage::Load24BitsTGAImage(const char * filename)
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
