#pragma once

#include <stdio.h>
#include <string.h>
#include <stdint.h>

static const int32_t BUFFER_SIZE = 8 * 1024;
static char s_buffer[BUFFER_SIZE];
static char* s_buffer_p = nullptr;

void InitLogger()
{
	s_buffer_p = s_buffer;
}

void LogToBuffer(const char* msg)
{
	int32_t num = strlen(msg);
	strcpy_s(s_buffer_p, BUFFER_SIZE, msg);
	
	s_buffer_p += num;
}

void LogIntegerToBuffer(int32_t num)
{
	sprintf_s(s_buffer_p, BUFFER_SIZE, "%10d", num);
	s_buffer_p += 10;
}

void SaveLog(const char* filename)
{
	FILE* file;
	if (0 != fopen_s(&file, filename, "w"))
	{
		return;
	}

	fwrite(s_buffer, s_buffer_p - s_buffer + 2, 1, file);
	fclose(file);
}

void DestroyLogger()
{
}