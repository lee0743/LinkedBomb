#pragma once

#include "GameDef.h"
#include "TGAImage.h"

class DynamicObject
{
public:
	DynamicObject(int32_t x, int32_t y, const TGAImage* pImage);

	inline int32_t GetX() const;
	inline void SetX(int32_t x);

	inline int32_t GetY() const;
	inline void SetY(int32_t y);

	inline const TGAImage* GetImage() const;
private:
	int32_t m_x;
	int32_t m_y;
	const TGAImage* m_pImage;
};

int32_t DynamicObject::GetX() const  
{ 
	return m_x; 
}

void DynamicObject::SetX(int32_t x)
{
	m_x = x;
}

int32_t DynamicObject::GetY() const  
{
	return m_y; 
}

void DynamicObject::SetY(int32_t y)
{
	m_y = y;
}

const TGAImage* DynamicObject::GetImage() const
{
	assert(m_pImage != nullptr);
	return m_pImage;
}