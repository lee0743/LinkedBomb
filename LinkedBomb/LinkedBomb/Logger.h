#pragma once

#include <stdio.h>
#include <string.h>
#include <stdint.h>

static const int32_t BUFFER_SIZE = 8 * 1024;
static char s_buffer[BUFFER_SIZE];
static char* s_buffer_p = nullptr;
static size_t s_size_buffer_left = BUFFER_SIZE;

#define LOGMODE

#if !defined(LOGMODE)

#define InitLogger __noop
#define LogToBuffer __noop
#define LogIntegerToBuffer __noop
#define SaveLog __noop
#define DestroyLogger __noop 

#else	// defined(LOGMODE)

void InitLogger()
{
	s_buffer_p = s_buffer;
}

void LogToBuffer(const char* msg)
{
	size_t num = strlen(msg);
	strcpy_s(s_buffer_p, s_size_buffer_left, msg);

	s_buffer_p += num;
	s_size_buffer_left -= num;
}

void LogIntegerToBuffer(int32_t num)
{
	sprintf_s(s_buffer_p, s_size_buffer_left, "%10d", num);
	s_buffer_p += 10;
	s_size_buffer_left -= 10;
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

#endif	// #if !defined(LOGMODE)


