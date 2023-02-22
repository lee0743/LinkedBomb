#pragma once

#include <stdint.h>

void InitializeFPS();
void UpdateFPS(int64_t curTime);
bool GetFPS(int32_t* outFPS);