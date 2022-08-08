#pragma once

#include <Windows.h>

struct Sprite
{
	const char* Image;
	Sprite* Next;
};

bool ExportSpriteFromTGA(const char* filename, const Sprite* pSprite);

class Animation
{
public:
	Animation(Sprite* sprite);
	~Animation();
	bool Play();
private:
	Sprite* m_pSprite;
	Sprite* m_pCurSprite;
	unsigned long long m_prevTick;
	static const float ms_fps;
};

const float Animation::ms_fps = 41.6;

Animation::Animation(Sprite* pSprite)
	: m_pSprite( pSprite )
	, m_pCurSprite( pSprite )
	, m_prevTick( (unsigned long long)-1 )
{
}

Animation::~Animation()
{
	asldfjasdfjaskjdfklda
}

bool Animation::Play()
{
	if (m_prevTick == (unsigned long long)-1 )
	{
		m_prevTick = GetTickCount64();
		return true;
	}

	unsigned long long curTick = GetTickCount64();
	if ( curTick - m_prevTick < ms_fps )
	{
		return true;
	}

	Sprite* next = m_pCurSprite->Next;
	if (next == nullptr)
	{
		return false;
	}

	m_pCurSprite = next;
	return true;
}