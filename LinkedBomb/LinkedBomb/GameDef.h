#pragma once
#include <stdint.h>
#include <assert.h>

const int32_t BOMB_MAP_X = 16;
const int32_t BOMB_MAP_Y = 64;

const int32_t BOMB_IMAGE_SIZE = 64;

const int32_t ROW_BOMB_NUM = 10;
const int32_t COL_BOMB_NUM = 5;
const int32_t MAX_BOMB_COUNT = ROW_BOMB_NUM * COL_BOMB_NUM;

const int32_t FIRE_START_X = 336;
const int32_t FIRE_START_Y = 64;

#define WINDOW_WIDTH (480)
#define WINDOW_HEIGHT (800)

enum class eGameStatus
{
	FireFalling,
	Exploding,
	BombFallingAfterExploding,
	Scrolling,
};

enum class eDirection
{
	RIGHT,
	DOWN,
	LEFT,
	UP,
	COUNT
};

struct Bomb
{
	bool Exist;
	eDirection Direction;
	bool IsRotating;
	uint64_t prevTick;
	uint32_t FrameNum;
	uint32_t MaxFrameNum;
	char** ppSprite;
};

struct Pos
{
	int32_t X;
	int32_t Y;
};
