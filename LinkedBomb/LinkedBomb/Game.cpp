#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <time.h>

#include "Game.h"
#include "FPS.h"

Game* g_pGame = nullptr;

Game::Game()
	: m_pDDraw(nullptr)
	, m_pBackgroundImage(nullptr)
	, m_pFocusImage(nullptr)
	, m_pBombMapImage(nullptr)
	, m_pFireImage(nullptr)
	, m_shouldExplodeBomb(false)
	, m_bombNotExplodedCount(0)
	, m_focusedBombRow(0)
	, m_focusedBombCol(0)
	, m_focusX(FOCUS_START_X)
	, m_focusY(FOCUS_START_Y)
	, m_UpKeyDown(false)
	, m_RightKeyDown(false)
	, m_LeftKeyDown(false)
	, m_DownKeyDown(false)
	, m_SpaceKeyDown(false)
	, m_oldTickCount(0)
	, m_oldBombExplodeTick(0)
	, m_fireMoveTick(0)
	, m_checkBombMustGoDown(false)
	, m_shouldScrollUpBoard(false)
	, m_gameOver(false)
	, m_score(0)
	, m_comboCount(0)
{
	memset(m_pBombImage, 0, 4);

	memset(m_bombExist, 0, MAX_BOMB_COUNT);
	memset(m_bombDirections, 0, MAX_BOMB_COUNT);

	memset(m_explodingBombs, 0, MAX_BOMB_COUNT);

	memset(m_fpsString, 0, 64);
}

bool Game::Initialize(HWND hwnd)
{
	srand((unsigned int)GetTickCount64());

	m_pDDraw = new DDraw;
	m_pDDraw->Initialize(hwnd);

	m_pBackgroundImage = new TGAImage;
	if (m_pBackgroundImage->Load24BitsTGAImage("assets/background.tga") == false)
	{
		return false;
		assert(false);
	}

	const size_t numFile = 4;
	const char* fileName[numFile] = { "bombRight.tga", "bombDown.tga", "bombLeft.tga", "bombUP.tga" };
	for (size_t i = 0; i < numFile; ++i)
	{
		char fileFullName[64];
		sprintf_s(fileFullName, 64, "assets/%s", fileName[i]);

		m_pBombImage[i] = new TGAImage;
		if (m_pBombImage[i]->Load24BitsTGAImage(fileFullName) == false)
		{
			assert(false && "cannot find bomb image file");
			return false;
		}
	}

	m_pFocusImage = new TGAImage;
	if (m_pFocusImage->Load24BitsTGAImage("assets/focus.tga") == false)
	{
		assert(false && "cannot find focus image file");
		return false;
	}

	m_pBombMapImage = new TGAImage;
	if (m_pBombMapImage->Load24BitsTGAImage("assets/bombMap.tga") == false)
	{
		assert(false && "caanot find bombMap file");
		return false;
	}

	m_pFireImage = new TGAImage;
	if (m_pFireImage->Load24BitsTGAImage("assets/fire.tga") == false)
	{
		assert(false && "cannot find fire image file");
		return false;
	}

	for (size_t row = 0; row < ROW_BOMB_NUM; ++row)
	{
		for (size_t col = 0; col < COL_BOMB_NUM; ++col)
		{
			if (row >= 6)
			{
				m_bombExist[row][col] = true;
			}
			m_bombDirections[row][col] = (eDirection)(rand() % 4);
		}
	}

	m_fireObj.Create(FIRE_START_X, FIRE_START_Y, m_pFireImage);

	StartCalculateFPS();

	m_oldTickCount = GetTickCount64();
	m_oldBombExplodeTick = m_oldTickCount;
	m_fireMoveTick = m_oldTickCount;

	return true;
}

void Game::Update()
{
	m_currentTickCount = GetTickCount64();

	updateFocus();
	updateFire();
	updateBombDirection();
	updateBombPosition();
}

void Game::DrawScene()
{
	m_pDDraw->LockBackBuffer();
	m_pDDraw->ClearScreen();
	{
		m_pDDraw->DrawBitmap(0, 0, m_pBackgroundImage->GetWidth(), m_pBackgroundImage->GetHeight(), m_pBackgroundImage->GetImage());
		m_pDDraw->DrawBitmap(BOMB_MAP_X, BOMB_MAP_Y, m_pBombMapImage->GetWidth(), m_pBombMapImage->GetHeight(), m_pBombMapImage->GetImage());
		m_pDDraw->DrawBitmapWithColorKey(m_focusX, m_focusY, m_pFocusImage->GetWidth(), m_pFocusImage->GetHeight(), m_pFocusImage->GetImage(), m_pFocusImage->GetPixel(30, 30));
		
		DrawDynamicObj(m_fireObj.GetX(), m_fireObj.GetY(), &m_fireObj);

		for (int32_t row = 0; row < ROW_BOMB_NUM; ++row)
		{
			for (int32_t col = 0; col < COL_BOMB_NUM; ++col)
			{
				if (m_bombExist[row][col])
				{
					eDirection direction = m_bombDirections[row][col];
					m_pDDraw->DrawBitmapWithColorKey(BOMB_MAP_X - 11 + col * BOMB_IMAGE_SIZE, BOMB_MAP_Y - 11 + row * BOMB_IMAGE_SIZE, 86, 86, m_pBombImage[(int32_t)direction]->GetImage(), m_pBombImage[0]->GetPixel(0, 0));
				}
			}
		}

		drawLine();
	}
	m_pDDraw->UnlockBackBuffer();

	HDC hdc = m_pDDraw->GetDC();
	{
		SetBkMode(hdc, TRANSPARENT);

		COLORREF oldColor = GetTextColor(hdc);
		COLORREF color = 0x0000FF00;

		SetTextColor(hdc, color);

		RECT rt = { 0, 0, 160, 20 };

		DrawText(hdc, m_fpsString, -1, &rt, DT_LEFT);

		SetTextColor(hdc, oldColor);
	}
	m_pDDraw->ReleaseDC(hdc);

	m_pDDraw->Blt();
	UpdateFPS();

	int32_t fps;
	bool bFPSChanged = GetFPS(&fps);

	if (bFPSChanged)
	{
		wsprintf(m_fpsString, L"FPS: %u, Score: %u\n", fps, m_score);

		if (m_gameOver)
		{
			wsprintf(m_fpsString, L"Game Over!!\n");
			m_shouldExplodeBomb = true;
		}
	}

	// wsprintf(fpsString, L"FPS: %u\n", fps);
}

void Game::OnUpdateWindowPos()
{
	m_pDDraw->OnUpdateWindowPos();
}

void Game::OnKeyPressed(WPARAM wparam)
{
	switch (wparam)
	{
	case VK_UP:
	{
		m_UpKeyDown = true;
		break;
	}
	case VK_DOWN:
	{
		m_DownKeyDown = true;
		break;
	}
	case VK_RIGHT:
	{
		m_RightKeyDown = true;
		break;
	}
	case VK_LEFT:
	{
		m_LeftKeyDown = true;
		break;
	}
	case VK_SPACE:
	{
		m_SpaceKeyDown = true;
		break;
	}
	default:
		break;
	}
}

void Game::DrawDynamicObj(int32_t x, int32_t y, const DynamicObject* pObj)
{
	const TGAImage* pImage = pObj->GetImage();
	m_pDDraw->DrawBitmapWithColorKey(x, y, pImage->GetWidth(), pImage->GetHeight(), pImage->GetImage(), pObj->GetColorKey());
}

void Game::updateFocus()
{
	if (m_UpKeyDown)
	{
		m_UpKeyDown = false;

		if (m_focusY == FOCUS_START_Y)
		{
			m_focusY = FOCUS_END_Y;
			m_focusedBombRow = ROW_BOMB_NUM - 2;
		}
		else
		{
			m_focusY -= 64;
			--m_focusedBombRow;
		}
	}

	if (m_DownKeyDown)
	{
		m_DownKeyDown = false;

		if (m_focusY == FOCUS_END_Y)
		{
			m_focusY = FOCUS_START_Y;
			m_focusedBombRow = 0;
		}
		else
		{
			m_focusY += 64;
			++m_focusedBombRow;

		}
	}

	if (m_RightKeyDown)
	{
		m_RightKeyDown = false;

		if (m_focusX == FOCUS_END_X)
		{
			m_focusX = FOCUS_START_X;
			m_focusedBombCol = 0;
		}
		else
		{
			m_focusX += 64;
			++m_focusedBombCol;
		}
	}

	if (m_LeftKeyDown)
	{
		m_LeftKeyDown = false;

		if (m_focusX == FOCUS_START_X)
		{
			m_focusX = FOCUS_END_X;
			m_focusedBombCol = COL_BOMB_NUM - 1;
		}
		else
		{
			m_focusX -= 64;
			--m_focusedBombCol;
		}
	}
}

void Game::updateBombDirection()
{
	if (m_SpaceKeyDown == false)
	{
		return;
	}

	m_SpaceKeyDown = false;

	if (m_bombExist[m_focusedBombRow][m_focusedBombCol])
	{
		eDirection* direction = &m_bombDirections[m_focusedBombRow][m_focusedBombCol];
		switch (*direction)
		{
		case eDirection::RIGHT:
			*direction = eDirection::DOWN;
			break;
		case eDirection::DOWN:
			*direction = eDirection::LEFT;
			break;
		case eDirection::LEFT:
			*direction = eDirection::UP;
			break;
		case eDirection::UP:
			*direction = eDirection::RIGHT;
			break;
		default:
			assert(false);
		}
	}
}

void Game::updateBombPosition()
{
	uint64_t elaspedBombExplodeTick = m_currentTickCount - m_oldBombExplodeTick;

	if (elaspedBombExplodeTick <= BOMB_EXPLODE_INTERVAL)
	{
		return;
	}

	m_oldBombExplodeTick = m_currentTickCount;

	if (m_shouldExplodeBomb)
	{
		Pos bombsLinkedWithExploded[MAX_BOMB_COUNT] = { 0, };
		uint32_t bombsLinkedWithExplodedCount = 0;

		for (uint32_t i = 0; i < m_bombNotExplodedCount; ++i)
		{
			const int32_t x = m_explodingBombs[i].X;
			const int32_t y = m_explodingBombs[i].Y;
			m_bombExist[y][x] = false;

			++m_bombExplodedCount;
			++m_comboCount;

			if (x + 1 < COL_BOMB_NUM && m_bombExist[y][x + 1] && m_bombDirections[y][x + 1] == eDirection::LEFT)
			{
				bombsLinkedWithExploded[bombsLinkedWithExplodedCount++] = { x + 1, y };
			}

			if (y + 1 < ROW_BOMB_NUM - 1 && m_bombExist[y + 1][x] && m_bombDirections[y + 1][x] == eDirection::UP)
			{
				bombsLinkedWithExploded[bombsLinkedWithExplodedCount++] = { x, y + 1 };
			}

			if (x - 1 >= 0 && m_bombExist[y][x - 1] && m_bombDirections[y][x - 1] == eDirection::RIGHT)
			{
				bombsLinkedWithExploded[bombsLinkedWithExplodedCount++] = { x - 1, y };
			}

			if (y - 1 >= 0 && m_bombExist[y - 1][x] && m_bombDirections[y - 1][x] == eDirection::DOWN)
			{
				bombsLinkedWithExploded[bombsLinkedWithExplodedCount++] = { x, y - 1 };
			}
		}

		if (bombsLinkedWithExplodedCount == 0)
		{
			m_shouldExplodeBomb = false;
			m_checkBombMustGoDown = true;

			int32_t bonus = (m_comboCount - 2) / 2;
			int32_t bonusAbs = bonus >= 0 ? bonus : -bonus;

			m_score = m_score + 100 * (bonus + bonusAbs) * (bonus + bonusAbs) + 100 * m_bombExplodedCount;

			m_comboCount = 1;
		}

		for (uint32_t i = 0; i < bombsLinkedWithExplodedCount; ++i)
		{
			m_explodingBombs[i] = bombsLinkedWithExploded[i];
		}
		m_bombNotExplodedCount = bombsLinkedWithExplodedCount;
	}
	else
	{
		if (m_shouldScrollUpBoard)
		{
			m_shouldScrollUpBoard = false;

			for (size_t row = 1; row < ROW_BOMB_NUM; ++row)
			{
				for (size_t col = 0; col < COL_BOMB_NUM; ++col)
				{
					if (m_bombExist[row][col])
					{
						m_bombExist[row - 1][col] = m_bombExist[row][col];
						m_bombDirections[row - 1][col] = m_bombDirections[row][col];
						m_bombExist[row][col] = false;
					}
				}
			}

			for (size_t col = 0; col < COL_BOMB_NUM; ++col)
			{
				if (m_bombExist[0][col])
				{
					m_gameOver = true;
					return;
				}

				m_bombExist[ROW_BOMB_NUM - 1][col] = true;
				m_bombDirections[ROW_BOMB_NUM - 1][col] = (eDirection)(rand() % 4);
			}
		}

		if (!m_checkBombMustGoDown)
		{
			return;
		}

		bool stopBombGoDown = true;

		for (int32_t row = ROW_BOMB_NUM - 2; row >= 0; --row)
		{
			for (int32_t col = 0; col < COL_BOMB_NUM; ++col)
			{
				if (m_bombExist[row][col])
				{
					if (row + 1 <= ROW_BOMB_NUM - 1 && !m_bombExist[row + 1][col])
					{
						stopBombGoDown = false;

						m_bombExist[row + 1][col] = m_bombExist[row][col];
						m_bombExist[row][col] = false;

						if (m_bombDirections[row][col] == eDirection::RIGHT || m_bombDirections[row][col] == eDirection::LEFT)
						{
							m_bombDirections[row + 1][col] = m_bombDirections[row][col];
						}
						else if (m_bombDirections[row][col] == eDirection::UP)
						{
							m_bombDirections[row + 1][col] = eDirection::DOWN;
						}
						else
						{
							m_bombDirections[row + 1][col] = eDirection::UP;
						}
					}
				}
			}
		}

		if (stopBombGoDown)
		{
			m_checkBombMustGoDown = false;
		}
	}
}

void Game::updateFire()
{
	uint64_t elaspedFireMoveTick = m_currentTickCount - m_fireMoveTick;

	if (elaspedFireMoveTick < 500 || m_shouldExplodeBomb)
	{
		return;
	}

	m_fireMoveTick = m_currentTickCount;
	
	int32_t fireY = m_fireObj.GetY();

	fireY += 64;
	
	if (fireY > FIRE_END_Y)
	{
		fireY = FIRE_START_Y;
		m_shouldScrollUpBoard = true;
	}

	int32_t distanceFireMoved = fireY - FIRE_START_Y;
	if (!m_shouldExplodeBomb && distanceFireMoved % 64 == 0)
	{
		int32_t rowToCheckFired = distanceFireMoved / 64;
		if (m_bombExist[rowToCheckFired][COL_BOMB_NUM - 1] && m_bombDirections[rowToCheckFired][COL_BOMB_NUM - 1] == eDirection::RIGHT && rowToCheckFired != ROW_BOMB_NUM - 1)
		{
			m_shouldExplodeBomb = true;
			m_explodingBombs[m_bombNotExplodedCount++] = { COL_BOMB_NUM - 1, rowToCheckFired };
		}
	}
	
	m_fireObj.SetY(fireY);
}

void Game::drawLine()
{
	char* pBits[WINDOW_WIDTH * 4 * 2] = { 0, };

	int32_t* p = (int32_t*)pBits;
	int32_t width = m_pBombMapImage->GetWidth();

	for (size_t i = 0; i < width; ++i)
	{
		p[i] = 0x00ff0000;
		p[i + width] = 0x00ff0000;
	}

	m_pDDraw->DrawBitmap(16, 128, width, 2, (const char*)pBits);

	for (size_t i = 0; i < width; ++i)
	{
		p[i] = 0x000000ff;
		p[i + width] = 0x000000ff;
	}

	m_pDDraw->DrawBitmap(16, 640, width, 2, (const char*)pBits);
}

Game::~Game()
{
	if (m_pDDraw)
	{
		delete m_pDDraw;
		m_pDDraw = nullptr;
	}

	if (m_pBackgroundImage)
	{
		delete m_pBackgroundImage;
		m_pBackgroundImage = nullptr;
	}

	for (size_t i = 0; i < 4; ++i)
	{
		if (m_pBombImage[i])
		{
			delete m_pBombImage[i];
			m_pBombImage[i] = nullptr;
		}
	}

	if (m_pFocusImage)
	{
		delete m_pFocusImage;
		m_pFocusImage = nullptr;
	}

	if (m_pBombMapImage)
	{
		delete m_pBombMapImage;
		m_pBombMapImage = nullptr;
	}

	if (m_pFireImage)
	{
		delete m_pFireImage;
		m_pFireImage = nullptr;
	}
}
