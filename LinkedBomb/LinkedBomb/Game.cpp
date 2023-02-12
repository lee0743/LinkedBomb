#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <time.h>

#include "Game.h"
#include "FPS.h"
#include "Logger.h"

Game* g_pGame = nullptr;

Game::Game()
	: m_pDDraw( nullptr )
	, m_pBackgroundImage( nullptr )
	, m_pFocusImage( nullptr )
	, m_pBombMapImage( nullptr )
	, m_pFireImage( nullptr )
	, m_queueStart( 0 )
	, m_queueEnd( 0 )
	, m_queueCount( 0 )
	, m_focusedY( 1 )
	, m_focusedX( 0 )
	, m_KeyPressed_Up( false )
	, m_KeyPressed_Right( false )
	, m_KeyPressed_Left( false )
	, m_KeyPressed_Down( false )
	, m_KeyPressed_Space( false )
	, m_explodeTick( 0 )
	, m_fireLastMovedTick( 0 )
	, m_bKeepBombFalling( false )
	, m_bScrollBoard( false )
	, m_gameOver( false )
	, m_score( 0 )
	, m_comboCount( 0 )
	, m_gameStatus(eGameStatus::FireFalling)
	, m_pBombImage{ 0, }
	, m_fpsString{ 0, }
	, m_pFire( nullptr )
{
	memset( m_pBombs, 0, sizeof( m_pBombs ) );
}

bool Game::Initialize( HWND hwnd )
{
	uint32_t seed = (uint32_t)GetTickCount64();
	srand( seed );

	m_pDDraw = new DDraw;
	m_pDDraw->Initialize(hwnd);

	InitLogger();
	LogToBuffer("[SEED] : ");
	LogIntegerToBuffer(seed);
	LogToBuffer("\n");

	m_pBackgroundImage = new TGAImage;
	if (m_pBackgroundImage->LoadTGA( "assets/background.tga" ) == false)
	{
		assert( false && "cannot find background image file" );
		return false;
	}

	const size_t numFile = 4;
	const char* fileName[ numFile ] = { "bombRight", "bombDown", "bombLeft", "bombUP" };

	for (size_t i = 0; i < numFile; ++i)
	{
		char fileFullName[ 64 ];
		sprintf_s( fileFullName, 64, "assets/%s.tga", fileName[ i ] );

		m_pBombImage[ i ] = new TGAImage;
		if (m_pBombImage[ i ]->LoadTGA( fileFullName ) == false)
		{
			assert( false && "cannot find bomb image file" );
			return false;
		}
	}

	m_pFocusImage = new TGAImage;
	if (m_pFocusImage->LoadTGA( "assets/focus.tga" ) == false)
	{
		assert( false && "cannot find focus image file" );
		return false;
	}

	m_pBombMapImage = new TGAImage;
	if (m_pBombMapImage->LoadTGA( "assets/bombMap.tga" ) == false)
	{
		assert( false && "caanot find bombMap file" );
		return false;
	}

	m_pFireImage = new TGAImage;
	if (m_pFireImage->LoadTGA( "assets/fire.tga" ) == false)
	{
		assert( false && "cannot find fire image file" );
		return false;
	}

	FILE* file = nullptr;
	fopen_s( &file, "assets/bombBatch.tga", "r" );

	if (!file)
	{
		assert( false );
		return false;
	}

	TGAHeader header;
	fread( &header, sizeof( TGAHeader ), 1, file );

	uint32_t batchWidth = header.Width;
	uint32_t batchHeight = header.Height;

	const int32_t TMP_SIZE = batchWidth * batchHeight * 3;
	char* pTemp = (char*)malloc( TMP_SIZE );
	fread( pTemp, TMP_SIZE, 1, file );

	fclose( file );

	m_pBuffer = new char[ batchWidth * batchHeight * 4 ];
	const char* pSrcEntry = pTemp + batchWidth * 3 * ( batchHeight - 1 );
	char* pDest = m_pBuffer;

	const int32_t IMG_SIZE = 86;
	for (int32_t offset = 0; offset < NUM_BOMB_SPRITE; ++offset)
	{
		const char* pSrc = pSrcEntry + ( IMG_SIZE * 3 * offset );

		for (int32_t y = 0; y < IMG_SIZE; ++y)
		{
			for (int32_t x = 0; x < IMG_SIZE; ++x)
			{
				*pDest++ = *pSrc++;
				*pDest++ = *pSrc++;
				*pDest++ = *pSrc++;
				*pDest++ = (char)255;
			}

			pSrc -= ( IMG_SIZE * 3 );
			pSrc -= ( batchWidth * 3 );
		}
	}

	free( pTemp );

	for (int32_t i = 0; i < MAX_FRAME_NUM; ++i)
	{
		const int IMG_OFFSET = ( IMG_SIZE * IMG_SIZE * 4 );

		m_pBombUpSprite[ i ] = m_pBuffer + IMG_OFFSET * i;
		m_pBombRightSprite[ i ] = m_pBuffer + IMG_OFFSET * (MAX_FRAME_NUM + i );
		m_pBombDownSprite[ i ] = m_pBuffer + IMG_OFFSET * (MAX_FRAME_NUM * 2 + i );
		m_pBombLeftSprite[ i ] = m_pBuffer + IMG_OFFSET * (MAX_FRAME_NUM * 3 + i );
	}

	const uint64_t TICK = GetTickCount64();
	for (size_t row = 0; row < ROW_BOMB_NUM; ++row)
	{
		for (size_t col = 0; col < COL_BOMB_NUM; ++col)
		{
			Bomb* pBomb = &m_pBombs[ row ][ col ];
			pBomb->Exist = row >= 6;
			pBomb->Direction = eDirection::DOWN;
			pBomb->IsRotating = false;
			pBomb->FrameNum = 0;
			pBomb->MaxFrameNum = MAX_FRAME_NUM;
			pBomb->ppSprite = m_pBombDownSprite;
			pBomb->prevTick = TICK;
		}
	}

	m_pFire = new GameObject;
	m_pFire->Create( FIRE_START_X, FIRE_START_Y, m_pFireImage );

	InitializeFPS();

	return true;
}

void Game::Process()
{
	Update();
	DrawScene();
}

void Game::Update()
{
	m_curTick = GetTickCount64();

	UpdateFPS();

	int32_t fps;
	bool bFPSChanged = GetFPS(&fps);

	if (bFPSChanged)
	{
		wsprintf(m_fpsString, L"FPS: %u, Score: %u\n", fps, m_score);

		if (m_gameOver)
		{
			wsprintf(m_fpsString, L"Game Over!!\n");
		}
	}

	if (m_KeyPressed_Up)
	{
 		if (m_focusedY == 1)
		{
			m_focusedY = ROW_BOMB_NUM - 2;
		}
		else
		{
			--m_focusedY;
		}

		LogToBuffer("[KeyPressed] : UP\n");
		m_KeyPressed_Up = false;
	}

	if (m_KeyPressed_Down)
	{
		if (m_focusedY == ROW_BOMB_NUM - 2)
		{
			m_focusedY = 1;
		}
		else
		{
			++m_focusedY;
		}

		LogToBuffer("[KeyPressed] : DOWN\n");
		m_KeyPressed_Down = false;
	}

	if (m_KeyPressed_Right)
	{
		if (m_focusedX == COL_BOMB_NUM - 1)
		{
			m_focusedX = 0;
		}
		else
		{
			++m_focusedX;
		}

		LogToBuffer("[KeyPressed] : RIGHT\n");
		m_KeyPressed_Right = false;
	}

	if (m_KeyPressed_Left)
	{
		if (m_focusedX == 0)
		{
			m_focusedX = COL_BOMB_NUM - 1;
		}
		else
		{
			--m_focusedX;
		}

		LogToBuffer("[KeyPressed] : LEFT\n");
		m_KeyPressed_Left = false;
	}

	if (m_KeyPressed_Space == true && m_pBombs[m_focusedY][m_focusedX].Exist)
	{
		m_pBombs[m_focusedY][m_focusedX].IsRotating = true;
		m_KeyPressed_Space = false;

		LogToBuffer("[KeyPressed] : SPACE\n");
	}

	const uint64_t BOMB_ROTATE_TICK = 41;	// 24fps

	for (int row = 0; row < ROW_BOMB_NUM; ++row)
	{
		for (int col = 0; col < COL_BOMB_NUM; ++col)
		{
			Bomb* pBomb = &m_pBombs[row][col];

			const uint64_t ELASPED_TICK = m_curTick - pBomb->prevTick;
			if (!pBomb->IsRotating || ELASPED_TICK < BOMB_ROTATE_TICK)
			{
				continue;
			}
			pBomb->prevTick = m_curTick;
			
			pBomb->FrameNum++;

			if (pBomb->FrameNum <= pBomb->MaxFrameNum)
			{
				continue;
			}

			switch (pBomb->Direction)
			{
			case eDirection::RIGHT:
				pBomb->Direction = eDirection::DOWN;
				pBomb->ppSprite = m_pBombDownSprite;
				break;
			case eDirection::DOWN:
				pBomb->Direction = eDirection::LEFT;
				pBomb->ppSprite = m_pBombLeftSprite;
				break;
			case eDirection::LEFT:
				pBomb->Direction = eDirection::UP;
				pBomb->ppSprite = m_pBombUpSprite;
				break;
			case eDirection::UP:
				pBomb->Direction = eDirection::RIGHT;
				pBomb->ppSprite = m_pBombRightSprite;
				break;
			default:
				assert(false);
			}

			pBomb->IsRotating = false;
			pBomb->FrameNum = 0;
		}
	}

	switch (m_gameStatus)
	{
	case eGameStatus::FireFalling:
	{
		const uint64_t ELASPED_TICK = m_curTick - m_fireLastMovedTick;
		const uint64_t FIRE_MOVE_TICK = 500;
		if (ELASPED_TICK < FIRE_MOVE_TICK)
		{
			break;
		}

		m_fireLastMovedTick = m_curTick;

		int32_t fireY = m_pFire->GetY();

		fireY += 64;

		const int FIRE_MAX_DISTANCE = FIRE_END_Y - FIRE_START_Y;
		if (fireY > FIRE_MAX_DISTANCE)	// FIRE_
		{
			m_gameStatus = eGameStatus::Scrolling;

			fireY = 0;
			goto lb_exit;
		}

		if (fireY % 64 == 0)
		{
			const int32_t ROW_BOMB_INDEX = fireY / 64;
			if (m_pBombs[ROW_BOMB_INDEX][COL_BOMB_NUM - 1].Exist && m_pBombs[ROW_BOMB_INDEX][COL_BOMB_NUM - 1].Direction == eDirection::RIGHT && ROW_BOMB_INDEX != ROW_BOMB_NUM - 1)
			{
				LogToBuffer("Fired!!: ");
				LogIntegerToBuffer(ROW_BOMB_INDEX);
				LogToBuffer(", ");
				LogIntegerToBuffer(COL_BOMB_NUM - 1);
				LogToBuffer("\n");

				m_gameStatus = eGameStatus::Exploding;
				Enqueue(COL_BOMB_NUM - 1, ROW_BOMB_INDEX);
			}
		}

	lb_exit:
		m_pFire->SetY(fireY);
	}
	break;
	case eGameStatus::Exploding:
	{
		const uint64_t ELASPED_TICK = m_curTick - m_explodeTick;
		if (ELASPED_TICK <= BOMB_EXPLODE_TICK)
		{
			break;
		}
		m_explodeTick = m_curTick;

		LogToBuffer("Exploding!!");

		size_t numExplodingBomb = GetNumExplodingBomb();
		while (numExplodingBomb-- != 0)
		{
			int32_t x;
			int32_t y;
			Dequeue(&x, &y);

			m_pBombs[y][x].Exist = false;
			++m_numExplodedBomb;
			++m_comboCount;

			if (x + 1 < COL_BOMB_NUM && m_pBombs[y][x + 1].Exist && !m_pBombs[y][x + 1].IsRotating)
			{
				if (m_pBombs[y][x + 1].Direction == eDirection::LEFT)
				{
					Enqueue(x + 1, y);
				}
			}

			if (y + 1 < ROW_BOMB_NUM - 1 && m_pBombs[y + 1][x].Exist && !m_pBombs[y + 1][x].IsRotating)
			{
				if (m_pBombs[y + 1][x].Direction == eDirection::UP)
				{
					Enqueue(x, y + 1);
				}
			}

			if (x - 1 >= 0 && m_pBombs[y][x - 1].Exist && !m_pBombs[y][x - 1].IsRotating)
			{
				if (m_pBombs[y][x - 1].Direction == eDirection::RIGHT)
				{
					Enqueue(x - 1, y);
				}
			}

			if (y - 1 >= 0 && m_pBombs[y - 1][x].Exist && !m_pBombs[y - 1][x].IsRotating)
			{
				if (m_pBombs[y - 1][x].Direction == eDirection::DOWN)
				{
					Enqueue(x, y - 1);
				}
			}
		}

		if (IsQueueEmpty())
		{
			m_gameStatus = eGameStatus::BombFallingAfterExploding;
		}
	}
	break;
	case eGameStatus::BombFallingAfterExploding:
	{
		const uint64_t ELASPED_TICK = m_curTick - m_explodeTick;
		if (ELASPED_TICK < BOMB_FALLING_TICK)
		{
			break;
		}
		m_explodeTick = m_curTick;

		LogToBuffer("Falling!!\n ");

		bool bStopBombFalling = true;

		for (int32_t row = ROW_BOMB_NUM - 2; row >= 0; --row)
		{
			for (int32_t col = 0; col < COL_BOMB_NUM; ++col)
			{
				if (!m_pBombs[row][col].Exist)
				{
					continue;
				}

				if (row + 1 <= ROW_BOMB_NUM - 1 && !m_pBombs[row + 1][col].Exist)
				{
					bStopBombFalling = false;

					m_pBombs[row + 1][col] = m_pBombs[row][col];
					m_pBombs[row][col].Exist = false;

					if (m_pBombs[row][col].Direction == eDirection::RIGHT || m_pBombs[row][col].Direction == eDirection::LEFT)
					{
						m_pBombs[row + 1][col].Direction = m_pBombs[row][col].Direction;
						// m_pBombs[row + 1][col].ppSprite = m_pBombs[row][col].ppSprite;
					}
					else if (m_pBombs[row][col].Direction == eDirection::UP)
					{
						m_pBombs[row + 1][col].Direction = eDirection::DOWN;
						m_pBombs[row + 1][col].ppSprite = m_pBombDownSprite;
					}
					else // eDirection::DOWN
					{
						m_pBombs[row + 1][col].Direction = eDirection::UP;
						m_pBombs[row + 1][col].ppSprite = m_pBombUpSprite;
					}
				}
			}
		}

		if (bStopBombFalling)
		{
			m_gameStatus = eGameStatus::FireFalling;
		}
		return;
	}
	break;
	case eGameStatus::Scrolling:
	{
		LogToBuffer("Scrolling!!\n");

		m_gameStatus = eGameStatus::FireFalling;
		for (size_t row = 1; row < ROW_BOMB_NUM; ++row)
		{
			for (size_t col = 0; col < COL_BOMB_NUM; ++col)
			{
				if (m_pBombs[row][col].Exist)
				{
					m_pBombs[row - 1][col] = m_pBombs[row][col];
					m_pBombs[row][col].Exist = false;
				}
			}
		}

		for (size_t col = 0; col < COL_BOMB_NUM; ++col)
		{
			if (m_pBombs[0][col].Exist)
			{
				m_gameOver = true;
				return;
			}

			Bomb* pBomb = &m_pBombs[ROW_BOMB_NUM - 1][col];
			pBomb->Exist = true;
			pBomb->Direction = (eDirection)(rand() % 4);

			switch (pBomb->Direction)
			{
			case eDirection::RIGHT:
				pBomb->ppSprite = m_pBombRightSprite;
				break;
			case eDirection::DOWN:
				pBomb->ppSprite = m_pBombDownSprite;
				break;
			case eDirection::LEFT:
				pBomb->ppSprite = m_pBombLeftSprite;
				break;
			case eDirection::UP:
				pBomb->ppSprite = m_pBombUpSprite;
				break;
			default:
				assert(false);
			}
		}

		return;
	default:
		assert(false && "undefind enum");
		return;
	}
	}
}

void Game::DrawScene()
{
	m_pDDraw->LockBackBuffer();
	m_pDDraw->ClearScreen();
	{
		m_pDDraw->DrawBitmap(0, 0, m_pBackgroundImage->GetWidth(), m_pBackgroundImage->GetHeight(), m_pBackgroundImage->GetImage());

		m_pDDraw->DrawBitmap(BOMB_MAP_X, BOMB_MAP_Y, m_pBombMapImage->GetWidth(), m_pBombMapImage->GetHeight(), m_pBombMapImage->GetImage());

		m_pDDraw->DrawBitmapWithColorKey(FOCUS_START_X + m_focusedX * BOMB_IMAGE_SIZE, FOCUS_START_Y + m_focusedY * BOMB_IMAGE_SIZE, m_pFocusImage->GetWidth(), m_pFocusImage->GetHeight(), m_pFocusImage->GetImage(), m_pFocusImage->GetPixel(30, 30));

		const TGAImage* pImage = m_pFire->GetImage();
		m_pDDraw->DrawBitmapWithColorKey(m_pFire->GetX(), m_pFire->GetY(), pImage->GetWidth(), pImage->GetHeight(), pImage->GetImage(), m_pFire->GetColorKey());

		int32_t yPos = BOMB_MAP_Y - 11;

		for (int32_t row = 0; row < ROW_BOMB_NUM; ++row)
		{
			int32_t xPos = BOMB_MAP_X - 11;

			for (int32_t col = 0; col < COL_BOMB_NUM; ++col)
			{
				if (!m_pBombs[row][col].Exist)
				{
					continue;
				}

				Bomb* pBomb = &m_pBombs[row][col];
				m_pDDraw->DrawBitmapWithColorKey( xPos, yPos, 86, 86, pBomb->ppSprite[ pBomb->FrameNum ] , m_pBombImage[ 0 ]->GetPixel( 0, 0 ) );
		
				xPos += BOMB_IMAGE_SIZE;
			}

			yPos += BOMB_IMAGE_SIZE;
		}

		const size_t COLOR_RED = 0x00ff0000;
		const size_t COLOR_BLUE = 0x000000ff;
		drawLine(128, COLOR_RED);
		drawLine(640, COLOR_BLUE);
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
		m_KeyPressed_Up = true;
		break;
	}
	case VK_DOWN:
	{
		m_KeyPressed_Down = true;
		break;
	}
	case VK_RIGHT:
	{
		m_KeyPressed_Right = true;
		break;
	}
	case VK_LEFT:
	{
		m_KeyPressed_Left = true;
		break;
	}
	case VK_SPACE:
	{
		m_KeyPressed_Space = true;
		break;
	}
	case VK_F2:
	{
		SaveLog("log.txt");
		assert(false);
	}
	break;
	default:
		break;
	}
}

void Game::OnKeyReleased(WPARAM wparam)
{
	switch (wparam)
	{
	case VK_UP:
	{
		m_KeyPressed_Up = false;
		break;
	}
	case VK_DOWN:
	{
		m_KeyPressed_Down = false;
		break;
	}
	case VK_RIGHT:
	{
		m_KeyPressed_Right = false;
		break;
	}
	case VK_LEFT:
	{
		m_KeyPressed_Left = false;
		break;
	}
	case VK_SPACE:
	{
		m_KeyPressed_Space = false;
		break;
	}
	default:
		break;
	}
}

void Game::Enqueue(const int32_t x, const int32_t y)
{
	m_pExplodingQueue[ m_queueEnd ] = { x, y };
	m_queueEnd = ( m_queueEnd + 1 ) % MAX_BOMB_COUNT;
	m_queueCount++;
}

bool Game::Dequeue( int32_t* pOutX, int32_t* pOutY )
{
	if (m_queueCount == 0)
	{
		return false;
	}
	*pOutX = m_pExplodingQueue[ m_queueStart ].X;
	*pOutY = m_pExplodingQueue[ m_queueStart ].Y;

	m_queueStart = ( m_queueStart + 1 ) % MAX_BOMB_COUNT;
	m_queueCount--;

	return true;
}

bool Game::IsQueueEmpty()
{
	return m_queueCount == 0;
}

size_t Game::GetNumExplodingBomb()
{
	return m_queueCount;
}

void Game::updateFire()
{
	uint64_t ELASPED_TICK = m_curTick - m_fireLastMovedTick;
	uint64_t FIRE_MOVE_TICK = 500;
	if (ELASPED_TICK < FIRE_MOVE_TICK || m_gameStatus != eGameStatus::FireFalling)
	{
		return;
	}
	m_fireLastMovedTick = m_curTick;
	
	int32_t fireY = m_pFire->GetY();

	fireY += 64;
	
	const int FIRE_MAX_DISTANCE = FIRE_END_Y - FIRE_START_Y;
	if (fireY > FIRE_MAX_DISTANCE)	// FIRE_
	{
		m_gameStatus = eGameStatus::Scrolling;

		fireY = 0;
		goto lb_exit;
	}

	if (fireY % 64 == 0)
	{
		const int32_t ROW_BOMB_INDEX = fireY / 64;
		if (m_pBombs[ROW_BOMB_INDEX][COL_BOMB_NUM - 1].Exist && m_pBombs[ROW_BOMB_INDEX][COL_BOMB_NUM - 1].Direction == eDirection::RIGHT && ROW_BOMB_INDEX != ROW_BOMB_NUM - 1)
		{
			LogToBuffer("Fired!!: ");
			LogIntegerToBuffer(ROW_BOMB_INDEX);
			LogToBuffer(", ");
			LogIntegerToBuffer(COL_BOMB_NUM - 1);
			LogToBuffer("\n");

			m_gameStatus = eGameStatus::Exploding;
			Enqueue(COL_BOMB_NUM - 1, ROW_BOMB_INDEX);
		}
	}

lb_exit:
	m_pFire->SetY(fireY);
}

void Game::drawLine(int32_t y, int32_t color)
{
	char* pBits[WINDOW_WIDTH * 4 * 2] = { 0, };

	int32_t* p = (int32_t*)pBits;
	int32_t width = m_pBombMapImage->GetWidth();

	for (int32_t i = 0; i < width; ++i)
	{
		p[i] = color;
		p[i + width] = color;
	}

	m_pDDraw->DrawBitmap(16, y, width, 2, (const char*)pBits);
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

	if (m_pFire)
	{
		delete m_pFire;
		m_pFire = nullptr;
	}

	if (m_pBuffer)
	{
		delete m_pBuffer;
		m_pBuffer = nullptr;
	}

	DestroyLogger();
}
