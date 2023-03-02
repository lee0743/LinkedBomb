#include <Windows.h>
#include <process.h>
#include <stdio.h>
#include <iostream>

#define NUMS_LEN (10 * 1024 * 1024)
#define NUM_THREAD (8)

typedef struct {
	unsigned long min;
	unsigned long max;
	int threadNum;
} THREAD_CONTEXT;

THREAD_CONTEXT g_context[NUM_THREAD] = {};
HANDLE g_Threads[NUM_THREAD];
unsigned long g_sum[NUM_THREAD] = {};

HANDLE g_hEvent = 0;

int ThreadFunc(void* pParam)
{
	THREAD_CONTEXT* pContext = (THREAD_CONTEXT*)(pParam);
	unsigned long min = pContext->min;
	unsigned long max = pContext->max;
	int threadNum = pContext->threadNum;

	unsigned long sum = 0;

	WaitForSingleObject(g_hEvent, INFINITE);

	for (unsigned long i = min; i < max; ++i)
	{
		sum += i;
	}

	g_sum[threadNum] = sum;
	return 0;
}


int main(void)
{
	int* nums = new int[NUMS_LEN];

	for (int i = 0; i < NUMS_LEN; ++i)
	{
		nums[i] = rand() % 100050 + 50;
	}

	g_hEvent = CreateEvent(nullptr, false, false, nullptr);
	
	int numPerThread = NUMS_LEN / NUM_THREAD;
	int numRemaining = NUMS_LEN % NUM_THREAD;

	for (int i = 0; i < NUM_THREAD; ++i)
	{
		g_context[i].min = 0 + numPerThread * i;
		g_context[i].max = g_context[i].min + numPerThread - 1;
		g_context[i].threadNum = i;

		if (i == NUM_THREAD - 1)
		{
			g_context[i].max += numRemaining;
		}

		unsigned int threadNo;
		g_Threads[i] = (HANDLE)_beginthreadex(nullptr, 0, (_beginthreadex_proc_type)ThreadFunc, &g_context, 0, &threadNo);
	}

	SetEvent(g_hEvent);
	WaitForMultipleObjects(NUM_THREAD, g_Threads, true, INFINITE);

	unsigned long sum = 0;
	for (int i = 0; i < NUM_THREAD; ++i)
	{
		sum += g_sum[i];
	}

	delete[] nums;
	return 0;
}