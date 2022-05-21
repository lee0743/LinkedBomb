#pragma once

#include <stdint.h>
#include <ddraw.h>

enum {
	DDSTATUS_SUCCEED,
	DDSTATUS_DD_CREATE_FAILED,
	DDSTATUS_DD7_CREATE_FAILED,
	DDSTATUS_SETCOPLEVEL_FAILED,
	DDSTATUS_PRIMARYBUFFER_FAILED,
	DDSTATUS_CLIPPER_CREATE_FAILED,
	DDSTATUS_BACKBUFFER_FAIED,
};

class DDraw
{
public:
	DDraw();
	~DDraw();

	int32_t Initialize(HWND hWnd);
	bool LockBackBuffer();
	void UnlockBackBuffer();
	void Blt();
	void ClearScreen();

	void OnUpdateWindowPos();
	void DrawRect(int32_t x, int32_t y, int32_t width, int32_t height, uint32_t color);
	bool DrawBitmap(int32_t x, int32_t y, int32_t width, int32_t height, const char* pBits);
	bool DrawBitmapWithColorKey(int32_t x, int32_t y, int32_t width, int32_t height, const char* pBits, uint32_t colorKey);

	HDC GetDC();
	void ReleaseDC(HDC hdc);
private:
	IDirectDraw* m_pDD = nullptr;
	IDirectDraw7* m_pDD7 = nullptr;
	IDirectDrawSurface7* m_pDDPrimary = nullptr;
	IDirectDrawSurface7* m_pDDBack = nullptr;
	IDirectDrawClipper* m_pClipper = nullptr;

	char* m_pLockedBackBuffer;
	int32_t m_lockedBackBufferPitch;

	HWND m_hWnd;
	RECT m_windowRect;
	uint32_t m_width;
	uint32_t m_height;
};

extern DDraw* pDDraw;