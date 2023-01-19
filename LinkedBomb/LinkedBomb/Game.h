#pragma once

#include "GameDef.h"
#include "DDraw.h"
#include "TGAImage.h"
#include "DynamicObject.h"

class Game final
{
public:
	Game();
	~Game();
	bool Initialize(HWND hwnd);
	void Update();
	void DrawScene();

	void OnUpdateWindowPos();
	void OnKeyPressed(WPARAM wparam);
	void OnKeyReleased(WPARAM wparam);
private:
	void DrawDynamicObj(int32_t x, int32_t y, const DynamicObject* pObj);

	inline void Exploding_Enqueue(const int32_t x, const int32_t y);
	inline bool Exploding_Dequeue(int32_t* pOutX, int32_t* pOutY);
	inline bool Exploding_Empty();
	inline size_t Exploding_Count();

	void updateFocus();
	void updateBombDirection();
	void updateBombPosition();
	void updateFire();
	void drawLine();

	enum
	{
		FOCUS_START_X = 16,
		FOCUS_START_Y = 64,
		FOCUS_END_X = 272,
		FOCUS_END_Y = 576,

		FIRE_START_Y = 64,
		FIRE_END_Y = 640,

		BOMB_EXPLODE_INTERVAL = 700,
		FIRE_MOVE_INTERVAL = 500,

		IMG_SIZE = 86,
		NUM_BOMB_SPRITE = 44,

		MAX_FRAME_NUM = 11,
	};

	DDraw* m_pDDraw;

	TGAImage* m_pBackgroundImage;
	TGAImage* m_pBombImage[4];
	TGAImage* m_pFocusImage;
	TGAImage* m_pBombMapImage;
	TGAImage* m_pFireImage;

	DynamicObject* m_pFire;

	Bomb m_pBombs[ROW_BOMB_NUM][COL_BOMB_NUM];

	eGameStatus m_gameStatus;

	bool m_shouldExplodeBomb;

	Pos m_pExplodingQueue[MAX_BOMB_COUNT];
	uint32_t m_queueStart;
	uint32_t m_queueEnd;
	uint32_t m_queueCount;

	int32_t m_focusedY;
	int32_t m_focusedX;

	wchar_t m_fpsString[64];

	bool m_KeyPressed_Up;
	bool m_KeyPressed_Right;
	bool m_KeyPressed_Left;
	bool m_KeyPressed_Down;
	bool m_KeyPressed_Space;

	uint64_t m_oldTick;
	uint64_t m_explodeTick;
	uint64_t m_fireLastMovedTick;
	uint64_t m_curTick;

	bool m_bKeepBombFalling;
	bool m_bScrollBoard;

	bool m_gameOver;
	uint32_t m_score;

	uint32_t m_bombExplodedCount;
	uint32_t m_comboCount;

	char* m_pBombUpSprite[ 11 ];
	char* m_pBombRightSprite[ 11 ];
	char* m_pBombDownSprite[ 11 ];
	char* m_pBombLeftSprite[ 11 ];
	char* m_pBuffer = nullptr;
};

extern Game* g_pGame;
