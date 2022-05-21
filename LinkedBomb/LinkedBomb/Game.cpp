#include <assert.h>
#include <string.h>
#include <time.h>

#include "Game.h"
#include "Frame.h"

Game* g_pGame = nullptr;

Game::Game()
	: pDDraw(nullptr)
	, pBGImage(nullptr)
	, g_pFocusImage(nullptr)
	, g_pBombMapImage(nullptr)
	, g_pFireImage(nullptr)
	, g_shouldExplodeBomb(false)
	, g_bombNotExplodedCount(0)
	, g_focusedBombRow(0)
	, g_focusedBombCol(0)
	, g_focusX(g_focusStartX)
	, g_focusY(g_focusStartY)
	, UpKeyDown(false)
	, RightKeyDown(false)
	, LeftKeyDown(false)
	, DownKeyDown(false)
	, SpaceKeyDown(false)
	, oldTickCount(0)
	, bombExplodeTick(0)
	, fireMoveTick(0)
	, checkBombMustGoDown(false)
	, fireX(336)
	, fireY(64)
{
	memset(pBombImage, 0, 4);

	memset(bBombExist, 0, MAX_BOMB_COUNT);
	memset(bombDirections, 0, MAX_BOMB_COUNT);

	memset(g_explodingBombs, 0, MAX_BOMB_COUNT);

	memset(g_fpsString, 0, 64);
}

void Game::Initialize(HWND hwnd)
{
	srand((uint32_t)time(NULL));

	pDDraw = new DDraw;
	pDDraw->Initialize(hwnd);

	pBGImage = new TGAImage;
	bool bImageLoaded = pBGImage->Load24BitsTGAImage("assets/background.tga");

	assert(bImageLoaded);

	pBombImage[0] = new TGAImage;
	bImageLoaded = pBombImage[0]->Load24BitsTGAImage("assets/bombRight.tga");

	assert(bImageLoaded);

	pBombImage[1] = new TGAImage;
	bImageLoaded = pBombImage[1]->Load24BitsTGAImage("assets/bombDown.tga");

	assert(bImageLoaded);

	pBombImage[2] = new TGAImage;
	bImageLoaded = pBombImage[2]->Load24BitsTGAImage("assets/bombLeft.tga");

	assert(bImageLoaded);

	pBombImage[3] = new TGAImage;
	bImageLoaded = pBombImage[3]->Load24BitsTGAImage("assets/bombUP.tga");

	assert(bImageLoaded);

	g_pFocusImage = new TGAImage;
	bImageLoaded = g_pFocusImage->Load24BitsTGAImage("assets/focus.tga");

	assert(bImageLoaded);

	g_pBombMapImage = new TGAImage;
	bImageLoaded = g_pBombMapImage->Load24BitsTGAImage("assets/bombMap.tga");

	assert(bImageLoaded);

	g_pFireImage = new TGAImage;
	bImageLoaded = g_pFireImage->Load24BitsTGAImage("assets/fire.tga");

	assert(bImageLoaded);

	for (size_t row = 0; row < ROW_BOMB_NUM; ++row)
	{
		for (size_t col = 0; col < COL_BOMB_NUM; ++col)
		{
			if (row >= 3)
			{
				bBombExist[row][col] = true;
			}
			bombDirections[row][col] = eDirecton::DOWN;
		}
	}

	StartCalculateFPS();

	oldTickCount = GetTickCount64();
	bombExplodeTick = oldTickCount;
	fireMoveTick = oldTickCount;
}

void Game::Update()
{
	if (UpKeyDown)
	{
		UpKeyDown = false;

		if (g_focusY == g_focusStartY)
		{
			g_focusY = g_focusEndY;
			g_focusedBombRow = ROW_BOMB_NUM - 1;
		}
		else
		{
			g_focusY -= 64;
			--g_focusedBombRow;
		}
	}

	if (DownKeyDown)
	{
		DownKeyDown = false;

		if (g_focusY == g_focusEndY)
		{
			g_focusY = g_focusStartY;
			g_focusedBombRow = 0;

		}
		else
		{
			g_focusY += 64;
			++g_focusedBombRow;

		}
	}

	if (RightKeyDown)
	{
		RightKeyDown = false;

		if (g_focusX == g_focusEndX)
		{
			g_focusX = g_focusStartX;
			g_focusedBombCol = 0;
		}
		else
		{
			g_focusX += 64;
			++g_focusedBombCol;
		}
	}

	if (LeftKeyDown)
	{
		LeftKeyDown = false;

		if (g_focusX == g_focusStartX)
		{
			g_focusX = g_focusEndX;
			g_focusedBombCol = COL_BOMB_NUM - 1;
		}
		else
		{
			g_focusX -= 64;
			--g_focusedBombCol;
		}
	}

	if (SpaceKeyDown)
	{
		SpaceKeyDown = false;

		if (bBombExist[g_focusedBombRow][g_focusedBombCol])
		{
			eDirecton* direction = &bombDirections[g_focusedBombRow][g_focusedBombCol];
			switch (*direction)
			{
			case eDirecton::RIGHT:
				*direction = eDirecton::DOWN;
				break;
			case eDirecton::DOWN:
				*direction = eDirecton::LEFT;
				break;
			case eDirecton::LEFT:
				*direction = eDirecton::UP;
				break;
			case eDirecton::UP:
				*direction = eDirecton::RIGHT;
				break;
			default:
				assert(false);
			}
		}
	}

	uint64_t tickCount = GetTickCount64();
	uint64_t elaspedBombExplodeTick = tickCount - bombExplodeTick;
	uint64_t elaspedFireMoveTick = tickCount - fireMoveTick;

	if (elaspedFireMoveTick > 500)
	{
		fireMoveTick = tickCount;

		if (checkBombMustGoDown)
		{
			bool stopBombGoDown = true;

			for (int32_t row = ROW_BOMB_NUM - 2; row >= 0; --row)
			{
				for (int32_t col = 0; col < COL_BOMB_NUM; ++col)
				{
					if (bBombExist[row][col])
					{

						if (row + 1 <= ROW_BOMB_NUM - 1 && !bBombExist[row + 1][col])
						{
							stopBombGoDown = false;

							bBombExist[row + 1][col] = bBombExist[row][col];
							bBombExist[row][col] = false;

							if (bombDirections[row][col] == eDirecton::RIGHT || bombDirections[row][col] == eDirecton::LEFT)
							{
								bombDirections[row + 1][col] = bombDirections[row][col];
							}
							else if (bombDirections[row][col] == eDirecton::UP)
							{
								bombDirections[row + 1][col] = eDirecton::DOWN;
							}
							else
							{
								bombDirections[row + 1][col] = eDirecton::UP;
							}
						}
					}
				}
			}

			if (stopBombGoDown)
			{
				checkBombMustGoDown = false;
			}
		}

		if (!g_shouldExplodeBomb)
		{
			fireY += 64;

			if (fireY > fireEndY)
			{
				fireY = fireStartY;
			}

			int32_t fireMovedDistance = fireY - fireStartY;
			if (!g_shouldExplodeBomb && fireMovedDistance % 64 == 0)
			{
				int32_t rowToCheckFired = fireMovedDistance / 64;
				if (bBombExist[rowToCheckFired][COL_BOMB_NUM - 1] && bombDirections[rowToCheckFired][COL_BOMB_NUM - 1] == eDirecton::RIGHT)
				{
					g_shouldExplodeBomb = true;
					g_explodingBombs[g_bombNotExplodedCount++] = { COL_BOMB_NUM - 1, rowToCheckFired };
				}
			}
		}
	}
	else if (elaspedBombExplodeTick > 1000)
	{
		bombExplodeTick = tickCount;

		if (g_shouldExplodeBomb)
		{
			Pos bombsLinkedWithExploded[MAX_BOMB_COUNT] = { 0, };
			uint32_t bombsLinkedWithExplodedCount = 0;

			for (uint32_t i = 0; i < g_bombNotExplodedCount; ++i)
			{
				const int32_t x = g_explodingBombs[i].X;
				const int32_t y = g_explodingBombs[i].Y;
				bBombExist[y][x] = false;

				if (x + 1 < COL_BOMB_NUM && bBombExist[y][x + 1] && bombDirections[y][x + 1] == eDirecton::LEFT)
				{
					bombsLinkedWithExploded[bombsLinkedWithExplodedCount++] = { x + 1, y };
				}

				if (y + 1 < ROW_BOMB_NUM && bBombExist[y + 1][x] && bombDirections[y + 1][x] == eDirecton::UP)
				{
					bombsLinkedWithExploded[bombsLinkedWithExplodedCount++] = { x, y + 1 };
				}

				if (x - 1 >= 0 && bBombExist[y][x - 1] && bombDirections[y][x - 1] == eDirecton::RIGHT)
				{
					bombsLinkedWithExploded[bombsLinkedWithExplodedCount++] = { x - 1, y };
				}

				if (y - 1 >= 0 && bBombExist[y - 1][x] && bombDirections[y - 1][x] == eDirecton::DOWN)
				{
					bombsLinkedWithExploded[bombsLinkedWithExplodedCount++] = { x, y - 1 };
				}
			}

			if (bombsLinkedWithExplodedCount == 0)
			{
				g_shouldExplodeBomb = false;
				checkBombMustGoDown = true;
			}

			for (uint32_t i = 0; i < bombsLinkedWithExplodedCount; ++i)
			{
				g_explodingBombs[i] = bombsLinkedWithExploded[i];
			}
			g_bombNotExplodedCount = bombsLinkedWithExplodedCount;
		}
	}
}

void Game::DrawScene()
{
	pDDraw->LockBackBuffer();
	{
		pDDraw->ClearScreen();
		pDDraw->DrawBitmap(0, 0, pBGImage->GetWidth(), pBGImage->GetHeight(), pBGImage->GetImage());
		pDDraw->DrawBitmap(BOMB_MAP_X, BOMB_MAP_Y, g_pBombMapImage->GetWidth(), g_pBombMapImage->GetHeight(), g_pBombMapImage->GetImage());

		for (size_t row = 0; row < ROW_BOMB_NUM; ++row)
		{
			for (size_t col = 0; col < COL_BOMB_NUM; ++col)
			{
				if (bBombExist[row][col])
				{
					eDirecton direction = bombDirections[row][col];
					pDDraw->DrawBitmapWithColorKey(BOMB_MAP_X + col * BOMB_IMAGE_SIZE, BOMB_MAP_Y + (row * BOMB_IMAGE_SIZE), BOMB_IMAGE_SIZE, BOMB_IMAGE_SIZE, pBombImage[(int32_t)direction]->GetImage(), pBombImage[0]->GetPixel(0, 0));
				}
			}
		}

		pDDraw->DrawBitmapWithColorKey(g_focusX, g_focusY, g_pFocusImage->GetWidth(), g_pFocusImage->GetHeight(), g_pFocusImage->GetImage(), g_pFocusImage->GetPixel(30, 30));
		pDDraw->DrawBitmapWithColorKey(fireX, fireY, g_pFireImage->GetWidth(), g_pFireImage->GetHeight(), g_pFireImage->GetImage(), g_pFireImage->GetPixel(0, 0));
	}
	pDDraw->UnlockBackBuffer();

	HDC hdc = pDDraw->GetDC();
	{
		SetBkMode(hdc, TRANSPARENT);

		COLORREF oldColor = GetTextColor(hdc);
		COLORREF color = 0x0000FF00;

		SetTextColor(hdc, color);

		RECT rt = { 0, 0, 80, 20 };

		DrawText(hdc, g_fpsString, -1, &rt, DT_LEFT);

		SetTextColor(hdc, oldColor);
	}
	pDDraw->ReleaseDC(hdc);

	pDDraw->Blt();

	UpdateFPS();

	int32_t fps;
	bool bFPSChanged = GetFPS(&fps);

	if (bFPSChanged)
	{
		wsprintf(g_fpsString, L"FPS: %u\n", fps);
	}

	// wsprintf(fpsString, L"FPS: %u\n", fps);
}

void Game::OnUpdateWindowPos()
{
	pDDraw->OnUpdateWindowPos();
}

void Game::OnKeyPressed(WPARAM wparam)
{
	switch (wparam)
	{
	case VK_UP:
	{
		UpKeyDown = true;
		break;
	}
	case VK_DOWN:
	{
		DownKeyDown = true;
		break;
	}
	case VK_RIGHT:
	{
		RightKeyDown = true;
		break;
	}
	case VK_LEFT:
	{
		LeftKeyDown = true;
		break;
	}
	case VK_SPACE:
	{
		SpaceKeyDown = true;
		break;
	}
	default:
		break;
	}
}

Game::~Game()
{
	if (pDDraw)
	{
		delete pDDraw;
		pDDraw = nullptr;
	}

	if (pBGImage)
	{
		delete pBGImage;
		pBGImage = nullptr;
	}

	for (size_t i = 0; i < 4; ++i)
	{
		if (pBombImage[i])
		{
			delete pBombImage[i];
			pBombImage[i] = nullptr;
		}
	}

	if (g_pFocusImage)
	{
		delete g_pFocusImage;
		g_pFocusImage = nullptr;
	}

	if (g_pBombMapImage)
	{
		delete g_pBombMapImage;
		g_pBombMapImage = nullptr;
	}

	if (g_pFireImage)
	{
		delete g_pFireImage;
		g_pFireImage = nullptr;
	}
}
