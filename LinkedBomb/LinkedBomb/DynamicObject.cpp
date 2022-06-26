#include "DynamicObject.h"

DynamicObject::DynamicObject()
	: m_x(0)
	, m_y(0)
	, m_pImage(nullptr)
{

}

bool DynamicObject::Create(int32_t x, int32_t y, const TGAImage * pImage)
{
	return Create(x, y, pImage, pImage->GetPixel(0, 0));
}

bool DynamicObject::Create(int32_t x, int32_t y, const TGAImage * pImage, uint32_t m_colorKey)
{
#ifndef _DEBUG
	if (pImage)
	{
		return false;
		assert(pImage != nullptr);
	}
#endif // !_DEBUG

	m_x = x;
	m_y = y;
	m_pImage = pImage;
	m_colorKey = pImage->GetPixel(0, 0);

	return true;
}
