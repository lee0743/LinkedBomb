#pragma once

#include "GameDef.h"
#include "TGAImage.h"

class GameObject
{
public:
	GameObject();
	void Create(int32_t x, int32_t y, const TGAImage* pImage);
	void Create(int32_t x, int32_t y, const TGAImage* pImage, uint32_t m_colorKey);

	inline int32_t GetX() const;
	inline void SetX(int32_t x);

	inline int32_t GetY() const;
	inline void SetY(int32_t y);

	inline uint32_t GetColorKey() const;

	inline const TGAImage* GetImage() const;
private:
	int32_t m_x;
	int32_t m_y;
	uint32_t m_colorKey;
	const TGAImage* m_pImage;
};

int32_t GameObject::GetX() const  
{ 
	return m_x; 
}

void GameObject::SetX(int32_t x)
{
	m_x = x;
}

int32_t GameObject::GetY() const  
{
	return m_y; 
}

void GameObject::SetY(int32_t y)
{
	m_y = y;
}

uint32_t GameObject::GetColorKey() const
{
	return m_colorKey;
}

const TGAImage* GameObject::GetImage() const
{
	assert(m_pImage != nullptr);
	return m_pImage;
}