#pragma once

#include "DDraw.h"
#include "TGAImage.h"

#define WINDOW_WIDTH (480)
#define WINDOW_HEIGHT (800)

struct Pos
{
	int32_t X;
	int32_t Y;
};

enum class eDirection
{
	RIGHT,
	DOWN,
	LEFT,
	UP,
	COUNT
};

class Game final
{
public:
	Game();
	~Game();
	void Initialize(HWND hwnd);
	void Update();
	void DrawScene();

	void OnUpdateWindowPos();
	void OnKeyPressed(WPARAM wparam);
private:
	void updateFocus();
	void updateBombDirection();
	void updateBombPosition();
	void updateFire();

	void drawBombImage();
	void drawLine();

	enum
	{
		BOMB_MAP_X = 16,
		BOMB_MAP_Y = 64,

		BOMB_IMAGE_SIZE = 64,

		ROW_BOMB_NUM = 10,
		COL_BOMB_NUM = 5,
		MAX_BOMB_COUNT = ROW_BOMB_NUM * COL_BOMB_NUM,

		FOCUS_START_X = 16,
		FOCUS_START_Y = 64,
		FOCUS_END_X = 272,
		FOCUS_END_Y = 576,

		FIRE_START_Y = 64,
		FIRE_END_Y = 640,

		BOMB_EXPLODE_INTERVAL = 700,
		FIRE_MOVE_INTERVAL = 500
	};

	DDraw* m_pDDraw;

	TGAImage* m_pBackgroundImage;
	TGAImage* m_pBombImage[4];
	TGAImage* m_pFocusImage;
	TGAImage* m_pBombMapImage;
	TGAImage* m_pFireImage;

	bool m_bombExist[ROW_BOMB_NUM][COL_BOMB_NUM];
	eDirection m_bombDirections[ROW_BOMB_NUM][COL_BOMB_NUM];

	bool m_shouldExplodeBomb;
	Pos m_explodingBombs[MAX_BOMB_COUNT];
	uint32_t m_bombNotExplodedCount;

	int32_t m_focusedBombRow;
	int32_t m_focusedBombCol;

	int32_t m_focusX;
	int32_t m_focusY;

	wchar_t m_fpsString[64];

	bool m_UpKeyDown;
	bool m_RightKeyDown;
	bool m_LeftKeyDown;
	bool m_DownKeyDown;
	bool m_SpaceKeyDown;

	uint64_t m_oldTickCount = GetTickCount64();
	uint64_t m_oldBombExplodeTick = m_oldTickCount;
	uint64_t m_fireMoveTick = m_oldTickCount;
	uint32_t m_currentTickCount;

	bool m_checkBombMustGoDown;
	bool m_shouldScrollUpBoard;

	int32_t m_fireX;
	int32_t m_fireY;

	bool m_gameOver;
	uint32_t m_score;

	uint32_t m_bombExplodedCount;
	uint32_t m_comboCount;

};

extern Game* g_pGame;
