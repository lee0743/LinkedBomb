#include "FPS.h"

#include <stdint.h>
#include <Windows.h>

static int32_t s_count = 0;
static int32_t s_oldFps = 0;
static int32_t s_fps = 0;
static int64_t s_oldTime = 0;

void StartCalculateFPS()
{
	s_oldTime = GetTickCount64();
}

void UpdateFPS()
{
	int64_t curTime = GetTickCount64();
	int64_t diffMilliseconds = (curTime - s_oldTime);

	if (diffMilliseconds > 1000)
	{
		s_oldTime = curTime;
		s_oldFps = s_fps;
		s_fps = s_count;
		s_count = 0;
	}
	else
	{
		++s_count;
	}
}

bool GetFPS(int32_t* outFPS)
{
	*outFPS = s_oldFps;
	return s_fps != s_oldFps;
}