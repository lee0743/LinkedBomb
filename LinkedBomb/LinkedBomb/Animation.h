#pragma once

#include <string.h>
#include <Windows.h>

class Animation
{
public:
	Animation(const char** ppImageList, const size_t ImageSize, const size_t Count , const size_t bitPerPixel, const float fps);
	~Animation();
	bool Play();
	void Reset();
	inline const char* GetCurrentImage();
	inline const size_t GetSpriteSize();
private:
	const char** m_ppImageList;
	const char** m_ppCurImage;
	const size_t m_numImage;
	const size_t m_ImageSize;
	const size_t m_bitPerPixel;
	const float m_fps;
	unsigned long long m_prevTick;
};

Animation::Animation(const char** ppImageList, const size_t ImageSize, const size_t Count, const size_t bitPerPixel, const float fps = 41.6)
	: m_ppImageList( ppImageList )
	, m_ppCurImage( ppImageList )
	, m_numImage( Count )
	, m_ImageSize( ImageSize )
	, m_bitPerPixel( bitPerPixel )
	, m_fps( fps )
	, m_prevTick( 0ULL )
{
}

Animation::~Animation()
{
	const char** ppImage = m_ppImageList;
	for (size_t i = 0; i < m_numImage; ++i)
	{
		delete[] *ppImage++;
	}

	delete[] m_ppImageList;
}

bool Animation::Play()
{
	if (m_prevTick == 0ULL)
	{
		m_prevTick = GetTickCount64();
		return true;
	}

	unsigned long long curTick = GetTickCount64();
	if (curTick - m_prevTick < m_fps)
	{
		return true;
	}

	if (m_ppCurImage - m_ppImageList >= (int)m_numImage - 1)
	{
		return false;
	}

	m_prevTick = curTick;
	m_ppCurImage++;

	return true;
}

void Animation::Reset()
{
	m_ppCurImage = m_ppImageList;
}

const char* Animation::GetCurrentImage()
{
	return *m_ppCurImage;
}

const size_t Animation::GetSpriteSize()
{
	return m_ImageSize;
}