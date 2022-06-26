#include "DynamicObject.h"

DynamicObject::DynamicObject(int32_t x, int32_t y, const TGAImage * pImage)
	: m_x(x)
	, m_y(y)
	, m_pImage(pImage)
{
	assert(pImage != nullptr);
}
