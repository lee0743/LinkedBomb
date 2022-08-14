#pragma once

#include <Windows.h>

extern bool ExportSpriteListFromTGA(const char* filename, char** ppOutSprite, const size_t numSprite, const size_t spriteSize);

class Animation
{
private:
	bool mb_isPlaying = false;
	char** m_ppSprites;
	unsigned int m_offset;
	const unsigned int m_numSprite;
	const unsigned int m_spriteSize;
	const unsigned int m_fps; 
public:
	Animation(char** ppSprites, const unsigned int numSprite, const unsigned int spriteSize, const unsigned int fps);
	~Animation();
	void Play();
	void Update();
	const char* GetCurrentSprite();
};

Animation::Animation(char** ppSprite, const unsigned int numSprite, const unsigned int spriteSize, const unsigned int fps)
	: m_ppSprites(ppSprite)
	, m_numSprite(numSprite)
	, m_spriteSize(spriteSize)
	, m_fps(fps)
	, m_offset(0)
{}

Animation::~Animation()
{
	unsigned int count = m_numSprite;
	char** pp = m_ppSprites;

	while (count-- != 0) {
		delete[] (*pp);
	}

	delete[] m_ppSprites;
}

void Animation::Play()
{
	mb_isPlaying = true;
}

const char* Animation::GetCurrentSprite()
{
	static unsigned long long prevTick = 0;
	
	char* ptr = *(m_ppSprites + m_offset);
	unsigned long long curTick = GetTickCount64();
	const float MILLI = (float)1 / m_fps * 1000;
	const float diffTick = (float)(curTick - prevTick);

	if (prevTick == 0)
	{
		prevTick = GetTickCount64();
		goto ret;
	}

	if (!mb_isPlaying || diffTick < MILLI)
	{
		goto ret;
	}
	prevTick = curTick;

	if (m_offset == (m_numSprite / 4))
	{
		m_ppSprites = m_ppSprites + m_offset;
		m_offset = 0;
		mb_isPlaying = false;
	}

	m_offset++;

ret:
	return ptr;
}