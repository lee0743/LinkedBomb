#pragma once

#include "DDraw.h"
#include "TGAImage.h"

struct Pos
{
	int32_t X;
	int32_t Y;
};

enum class eDirecton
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
	enum
	{
		BOMB_MAP_X = 16,
		BOMB_MAP_Y = 64,

		BOMB_IMAGE_SIZE = 64,

		ROW_BOMB_NUM = 10,
		COL_BOMB_NUM = 5,
		MAX_BOMB_COUNT = ROW_BOMB_NUM * COL_BOMB_NUM,

		g_focusStartX = 16,
		g_focusStartY = 64,
		g_focusEndX = 272,
		g_focusEndY = 640,

		fireStartY = 64,
		fireEndY = 640
	};

	DDraw* pDDraw;

	TGAImage* pBGImage;
	TGAImage* pBombImage[4];
	TGAImage* g_pFocusImage;
	TGAImage* g_pBombMapImage;
	TGAImage* g_pFireImage;

	bool bBombExist[ROW_BOMB_NUM][COL_BOMB_NUM];
	eDirecton bombDirections[ROW_BOMB_NUM][COL_BOMB_NUM];

	bool g_shouldExplodeBomb;
	Pos g_explodingBombs[MAX_BOMB_COUNT];
	uint32_t g_bombNotExplodedCount;

	int32_t g_focusedBombRow;
	int32_t g_focusedBombCol;

	int32_t g_focusX;
	int32_t g_focusY;

	wchar_t g_fpsString[64];

	bool UpKeyDown;
	bool RightKeyDown;
	bool LeftKeyDown;
	bool DownKeyDown;
	bool SpaceKeyDown;

	uint64_t oldTickCount = GetTickCount64();
	uint64_t bombExplodeTick = oldTickCount;
	uint64_t fireMoveTick = oldTickCount;

	bool checkBombMustGoDown;

	int32_t fireX = 336;
	int32_t fireY = 64;
};

extern Game* g_pGame;
