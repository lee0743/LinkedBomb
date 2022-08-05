#pragma once

#include <string.h>

class Animation
{
	Animation(const char* pSpriteSheet, const size_t numSprite, const size_t spriteSize, const size_t bitPerPixel);
	inline const char* GetCurrentSprite();
	inline const size_t GetSpriteSize();
private:
	const char* m_pSprite;
	const char* m_pCurrentSprite;
	const size_t m_numSprite;
	const size_t m_spriteSize;
	const size_t m_bitPerPixel;
};

Animation::Animation(const char* pSpriteSheet, const size_t numSprite, const size_t spriteSize, const size_t bitPerPixel)
	: m_pSprite( pSpriteSheet )
	, m_numSprite( numSprite )
	, m_spriteSize( spriteSize )
	, m_bitPerPixel( m_bitPerPixel )
{
}

const char* Animation::GetCurrentSprite()
{
	return m_pCurrentSprite;
}

const size_t Animation::GetSpriteSize()
{
	return m_spriteSize;
}