#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SEUCRE_NO_WARNINGS
#endif /* CRT_SECURE_NO_WARNINGS */

#include "DDraw.h"

static void getClippedArea(int32_t* pX, int32_t* pY, int32_t* pWidth, int32_t* pHeight, uint32_t screenWidth, uint32_t screenHeight, const char* src);

DDraw::DDraw()
	: m_pDD(nullptr)
	, m_pDD7(nullptr)
	, m_pDDPrimary(nullptr)
	, m_pDDBack(nullptr)
	, m_pClipper(nullptr)
	, m_hWnd(0)
	, m_windowRect({ 0, 0, 0, 0 })
	, m_pLockedBackBuffer(nullptr)
	, m_lockedBackBufferPitch(0)
	, m_width(0)
	, m_height(0)
{
}

DDraw::~DDraw()
{
	if (!m_pDDBack)
	{
		delete m_pDDBack;
		m_pDDBack = nullptr;
	}

	if (!m_pClipper)
	{
		delete m_pClipper;
		m_pClipper = nullptr;
	}

	if (!m_pDDPrimary)
	{
		delete m_pDDPrimary;
		m_pDDPrimary = nullptr;
	}

	if (!m_pDD7)
	{
		delete m_pDD7;
		m_pDD7 = nullptr;
	}

	if (!m_pDD)
	{
		delete m_pDD;
		m_pDD = nullptr;
	}
}

int32_t DDraw::Initialize(HWND hWnd)
{
	m_hWnd = hWnd;

	HRESULT hResult = DirectDrawCreate(nullptr, &m_pDD, nullptr);
	if (DD_OK != hResult)
	{
		return DDSTATUS_DD_CREATE_FAILED;
	}

	if (DD_OK != m_pDD->QueryInterface(IID_IDirectDraw7, (LPVOID*)&m_pDD7))
	{
		return DDSTATUS_DD7_CREATE_FAILED;
	}

	if (DD_OK != m_pDD7->SetCooperativeLevel(hWnd, DDSCL_NORMAL))
	{
		return DDSTATUS_SETCOPLEVEL_FAILED;
	}

	DDSURFACEDESC2 ddsd;
	memset(&ddsd, 0, sizeof(DDSURFACEDESC2));
	ddsd.dwSize = sizeof(DDSURFACEDESC2);
	ddsd.dwFlags = DDSD_CAPS;
	ddsd.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;

	if (DD_OK != m_pDD7->CreateSurface(&ddsd, &m_pDDPrimary, nullptr))
	{
		return DDSTATUS_PRIMARYBUFFER_FAILED;
	}

	if (DD_OK != m_pDD7->CreateClipper(0, &m_pClipper, nullptr))
	{
		return DDSTATUS_CLIPPER_CREATE_FAILED;
	}

	m_pClipper->SetHWnd(0, hWnd);
	m_pDDPrimary->SetClipper(m_pClipper);

	memset(&ddsd, 0, sizeof(DDSURFACEDESC));
	ddsd.dwSize = sizeof(DDSURFACEDESC2);
	ddsd.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT;
	ddsd.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | DDSCAPS_SYSTEMMEMORY;

	OnUpdateWindowPos();

	int32_t width = m_windowRect.right - m_windowRect.left;
	int32_t height = m_windowRect.bottom - m_windowRect.top;

	ddsd.dwWidth = width;
	ddsd.dwHeight = height;

	if (DD_OK != m_pDD7->CreateSurface(&ddsd, &m_pDDBack, nullptr))
	{
		return DDSTATUS_BACKBUFFER_FAIED;
	}

	m_width = width;
	m_height = height;

	return DDSTATUS_SUCCEED;
}

bool DDraw::LockBackBuffer()
{
	if (m_pDDBack)
	{
		DDSURFACEDESC2 ddsd;
		memset(&ddsd, 0, sizeof(DDSURFACEDESC2));
		ddsd.dwSize = sizeof(DDSURFACEDESC2);

		m_pDDBack->Lock(nullptr, &ddsd, DDLOCK_WAIT | DDLOCK_WRITEONLY, nullptr);

		m_pLockedBackBuffer = (char*)ddsd.lpSurface;
		m_lockedBackBufferPitch = ddsd.lPitch;

		return true;
	}

	return false;
}

void DDraw::UnlockBackBuffer()
{
	m_pDDBack->Unlock(nullptr);
}

void DDraw::Blt()
{
	m_pDDPrimary->Blt(&m_windowRect, m_pDDBack, nullptr, DDBLT_WAIT, nullptr);
}

void DDraw::ClearScreen()
{
	for (size_t row = 0; row < m_height; ++row)
	{
		for (size_t col = 0; col < m_width; ++col)
		{
			DWORD* pDest = (DWORD*)(m_pLockedBackBuffer + col * 4 + row * m_lockedBackBufferPitch);
			*pDest = 0xffffffff;
		}
	}
}

void DDraw::OnUpdateWindowPos()
{
	::GetClientRect(m_hWnd, &m_windowRect);
	::ClientToScreen(m_hWnd, (POINT*)&m_windowRect.left);
	::ClientToScreen(m_hWnd, (POINT*)&m_windowRect.right);
}

void DDraw::DrawRect(int32_t x, int32_t y, int32_t width, int32_t height, uint32_t color)
{
	int32_t startX = max(0, x);
	int32_t endX = min(x + width, (int32_t)m_width);

	int32_t startY = max(0, y);
	int32_t endY = min(y + height, (int32_t)m_height);

	for (int32_t row = startY; row < endY; ++row)
	{
		for (int32_t col = startX; col < endX; ++col)
		{
			uint32_t* pDest = (uint32_t*)(m_pLockedBackBuffer + col * 4 + row * m_lockedBackBufferPitch);
			*pDest = color;
		}
	}
}

bool DDraw::DrawBitmap(int32_t x, int32_t y, int32_t width, int32_t height, const char * pBits)
{
	const char* src = pBits;

	if (x > (int32_t)m_width || x + (int32_t)width < 0)
	{
		return false;
	}

	if (y > (int32_t)m_height || y + (int32_t)height < 0)
	{
		return false;
	}

	uint32_t clipedWidth = width;
	uint32_t clipedHeight = height;

	if (x < 0)
	{
		clipedWidth = x + (int32_t)width;
		src -= x * 4;
		x = 0;
	}

	if (y < 0)
	{
		clipedHeight = y + (int32_t)height;
		src -= (y * width * 4);
		y = 0;
	}

	if (x + width > (int32_t)m_width)
	{
		clipedWidth = m_width - x;
	}

	if (y + height > (int32_t)m_height)
	{
		clipedHeight = m_height - y;
	}

	char* dest = m_pLockedBackBuffer + y * m_lockedBackBufferPitch + x * 4;

	for (size_t row = 0; row < clipedHeight; ++row)
	{
		for (size_t col = 0; col < clipedWidth; ++col)
		{
			*(uint32_t*)dest = *(uint32_t*)src;
			src += 4;
			dest += 4;
		}

		src += abs((int32_t)width - (int32_t)clipedWidth) * 4;

		dest -= clipedWidth * 4;
		dest += m_lockedBackBufferPitch;
	}

	return true;
}

bool DDraw::DrawBitmapWithColorKey(int32_t x, int32_t y, int32_t width, int32_t height, const char* pBits, uint32_t colorKey)
{

	if (x > (int32_t)m_width || x + (int32_t)width < 0)
	{
		return false;
	}

	if (y > (int32_t)m_height || y + (int32_t)height < 0)
	{
		return false;
	}

	uint32_t clippedWidth = width;
	uint32_t clippedHeight = height;
	const char* src = pBits;
	getClippedArea(&x, &y, (int32_t*)&clippedWidth, (int32_t*)&clippedHeight, m_width, m_height, src);

	char* dest = m_pLockedBackBuffer + y * m_lockedBackBufferPitch + x * 4;

	for (size_t row = 0; row < clippedHeight; ++row)
	{
		for (size_t col = 0; col < clippedWidth; ++col)
		{
			if (colorKey != *(uint32_t*)src)
			{
				*(uint32_t*)dest = *(uint32_t*)src;
			}
			src += 4;
			dest += 4;
		}

		src += abs((int32_t)width - (int32_t)clippedWidth) * 4;

		dest += m_lockedBackBufferPitch;
		dest -= clippedWidth * 4;
	}

	return true;
}

HDC DDraw::GetDC()
{
	HDC hdc = nullptr;
	m_pDDBack->GetDC(&hdc);

	return hdc;
}

void DDraw::ReleaseDC(HDC hdc)
{
	m_pDDBack->ReleaseDC(hdc);
}

static void getClippedArea(int32_t* pX, int32_t* pY, int32_t* pWidth, int32_t* pHeight, uint32_t screenWidth, uint32_t screenHeight, const char* src)
{
	int32_t clippedWidth = *pWidth;
	int32_t clippedHeight = *pHeight;

	int32_t x = *pX;
	int32_t y = *pY;

	src -= min(0, x * 4);
	src -= min(0, y * *pWidth * 4);

	clippedWidth = min(clippedWidth, clippedWidth + x);
	clippedHeight = min(clippedHeight, clippedHeight + y);

	x = max(0, x);
	y = max(0, y);

	if (x + clippedWidth > (int32_t)screenWidth)
	{
		clippedWidth = screenWidth - x;
	}

	if (x + clippedHeight > (int32_t)screenHeight)
	{
		clippedHeight = screenHeight - y;
	}

	*pX = x;
	*pY = y;

	*pWidth = clippedWidth;
	*pHeight = clippedHeight;
}