// LinkedBomb.cpp : 애플리케이션에 대한 진입점을 정의합니다.
//

#include <assert.h>
#include <time.h>
#include <stdlib.h>

#include "TGAImage.h"
#include "DDraw.h"
#include "Frame.h"

#include "framework.h"
#include "LinkedBomb.h"

#define WINDOW_WIDTH (480)
#define WINDOW_HEIGHT (800)

#define MAX_LOADSTRING 100

// 전역 변수:
HINSTANCE hInst;                                // 현재 인스턴스입니다.
WCHAR szTitle[MAX_LOADSTRING];                  // 제목 표시줄 텍스트입니다.
WCHAR szWindowClass[MAX_LOADSTRING];            // 기본 창 클래스 이름입니다.

/* =================================================================================== */

HWND g_hWnd;

// TGA Image global varibales
TGAImage* pBGImage = nullptr;

TGAImage* pBombImage[4] = { 0, };
TGAImage* g_pFocusImage = nullptr;
TGAImage* g_pBombMapImage = nullptr;
TGAImage* g_pFireImage = nullptr;

// (game loop)should stop
bool g_shouldStop = false;

// bombMap image
const int32_t BOMB_MAP_X = 16;
const int32_t BOMB_MAP_Y = 64;

// bombMap related gloabal variable
enum class eDirecton
{
	RIGHT,
	DOWN,
	LEFT,
	UP,
	COUNT
};

const int32_t BOMB_IMAGE_SIZE = 64;

const int32_t ROW_BOMB_NUM = 10;
const int32_t COL_BOMB_NUM = 5;
const size_t MAX_BOMB_COUNT = (ROW_BOMB_NUM * COL_BOMB_NUM);

bool bBombExist[ROW_BOMB_NUM][COL_BOMB_NUM] = { 0, };
eDirecton bombDirections[ROW_BOMB_NUM][COL_BOMB_NUM] = { (eDirecton)0, };

// focusImage related global variable
int32_t g_focusStartX = 16;
int32_t g_focusStartY = 64;
int32_t g_focusEndX = g_focusStartX + BOMB_IMAGE_SIZE * (COL_BOMB_NUM - 1);
int32_t g_focusEndY = g_focusStartY + BOMB_IMAGE_SIZE * (ROW_BOMB_NUM - 1);

int32_t g_focusedBombRow = 0;
int32_t g_focusedBombCol = 0;

int32_t g_focusX = 16;
int32_t g_focusY = 64;

// fps inforamtion global variable
wchar_t g_fpsString[64] = { 0, };

struct Pos
{
	int32_t X;
	int32_t Y;
};

bool g_shouldExplodeBomb = false;
Pos g_explodingBombs[MAX_BOMB_COUNT] = { 0, };
uint32_t g_bombNotExplodedCount = 0;

/* =================================================================================== */

// 이 코드 모듈에 포함된 함수의 선언을 전달합니다:
ATOM                MyRegisterClass(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    // TODO: 여기에 코드를 입력합니다.

    // 전역 문자열을 초기화합니다.
    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_LINKEDBOMB, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    // 애플리케이션 초기화를 수행합니다:
    if (!InitInstance (hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_LINKEDBOMB));

	::SetMenu(g_hWnd, NULL);

	MSG msg;

	srand((uint32_t)time(NULL));

	pDDraw = new DDraw;
	pDDraw->Initialize(g_hWnd);

	pBGImage = new TGAImage;
	bool bImageLoaded = pBGImage->Load24BitsTGAImage("assets/background.tga");

	assert(bImageLoaded);

	pBombImage[0] = new TGAImage;
	bImageLoaded = pBombImage[0]->Load24BitsTGAImage("assets/bombRight.tga");

	assert(bImageLoaded);

	pBombImage[1] = new TGAImage;
	bImageLoaded = pBombImage[1]->Load24BitsTGAImage("assets/bombDown.tga");

	assert(bImageLoaded);

	pBombImage[2] = new TGAImage;
	bImageLoaded = pBombImage[2]->Load24BitsTGAImage("assets/bombLeft.tga");

	assert(bImageLoaded);

	pBombImage[3] = new TGAImage;
	bImageLoaded = pBombImage[3]->Load24BitsTGAImage("assets/bombUP.tga");

	assert(bImageLoaded);

	g_pFocusImage = new TGAImage;
	bImageLoaded = g_pFocusImage->Load24BitsTGAImage("assets/focus.tga");

	assert(bImageLoaded);

	g_pBombMapImage = new TGAImage;
	bImageLoaded = g_pBombMapImage->Load24BitsTGAImage("assets/bombMap.tga");

	assert(bImageLoaded);

	g_pFireImage = new TGAImage;
	bImageLoaded = g_pFireImage->Load24BitsTGAImage("assets/fire.tga");

	assert(bImageLoaded);

	for (size_t row = 0; row < ROW_BOMB_NUM; ++row)
	{
		for (size_t col = 0; col < COL_BOMB_NUM; ++col)
		{
			if (row >= 3)
			{
				bBombExist[row][col] = true;
			}
			bombDirections[row][col] = eDirecton::DOWN;
		}
	}

	StartCalculateFPS();

	uint64_t oldTickCount = GetTickCount64();
	uint64_t bombExplodeTick = oldTickCount;
	uint64_t fireMoveTick = oldTickCount;

	const int32_t fireStartY = g_focusStartY;
	const int32_t fireEndY = g_focusEndY;

	int32_t fireX = g_focusEndX + BOMB_IMAGE_SIZE;
	int32_t fireY = fireStartY;

	bool checkBombMustGoDown = false;

	while (true)
	{
		if (g_shouldStop)
		{
			break;
		}

		bool bHasMessage = PeekMessage(&msg, g_hWnd, 0, 0, PM_REMOVE);

		if (bHasMessage)
		{
			if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
			{
				TranslateMessage(&msg);
				DispatchMessage(&msg);
			}
		}
		else
		{
			uint64_t tickCount = GetTickCount64();
			uint64_t elaspedBombExplodeTick = tickCount - bombExplodeTick;
			uint64_t elaspedFireMoveTick = tickCount - fireMoveTick;

			if (elaspedFireMoveTick > 500)
			{
				fireMoveTick = tickCount;

				if (checkBombMustGoDown)
				{
					bool stopBombGoDown = true;

					for (int32_t row = ROW_BOMB_NUM - 1; row >= 0; --row)
					{
						for (int32_t col = 0; col < COL_BOMB_NUM; ++col)
						{
							if (bBombExist[row][col])
							{
								if (row + 1 < ROW_BOMB_NUM - 1 && !bBombExist[row + 1][col])
								{
									stopBombGoDown = false;

									bBombExist[row + 1][col] = bBombExist[row][col];

									if (bombDirections[row][col] == eDirecton::RIGHT || bombDirections[row][col] == eDirecton::LEFT)
									{
										bombDirections[row - 1][col] = bombDirections[row][col];
									}
									else if (bombDirections[row][col] == eDirecton::UP)
									{
										bombDirections[row - 1][col] = eDirecton::DOWN;
									}
									else
									{
										bombDirections[row - 1][col] = eDirecton::UP;
									}

									bBombExist[row][col] = false;
								}
							}
						}
					}

					if (stopBombGoDown)
					{
						checkBombMustGoDown = false;
					}
				}

				if (!g_shouldExplodeBomb)
				{
					fireY += 64;

					if (fireY > fireEndY)
					{
						fireY = fireStartY;
					}

					int32_t fireMovedDistance = fireY - fireStartY;
					if (!g_shouldExplodeBomb && fireMovedDistance % 64 == 0)
					{
						int32_t rowToCheckFired = fireMovedDistance / 64;
						if (bBombExist[rowToCheckFired][COL_BOMB_NUM - 1] && bombDirections[rowToCheckFired][COL_BOMB_NUM - 1] == eDirecton::RIGHT)
						{
							g_shouldExplodeBomb = true;
							g_explodingBombs[g_bombNotExplodedCount++] = { COL_BOMB_NUM - 1, rowToCheckFired };
						}
					}
				}
			}
			else if (elaspedBombExplodeTick > 1000)
			{
				bombExplodeTick = tickCount;

				if (g_shouldExplodeBomb)
				{
					Pos bombsLinkedWithExploded[MAX_BOMB_COUNT] = { 0, };
					uint32_t bombsLinkedWithExplodedCount = 0;

					for (uint32_t i = 0; i < g_bombNotExplodedCount; ++i)
					{
						const int32_t x = g_explodingBombs[i].X;
						const int32_t y = g_explodingBombs[i].Y;
						bBombExist[y][x] = false;

						if (x + 1 < COL_BOMB_NUM && bBombExist[y][x + 1] && bombDirections[y][x + 1] == eDirecton::LEFT)
						{
							bombsLinkedWithExploded[bombsLinkedWithExplodedCount++] = { x + 1, y };
						}

						if (y + 1 < ROW_BOMB_NUM && bBombExist[y + 1][x] && bombDirections[y + 1][x] == eDirecton::UP)
						{
							bombsLinkedWithExploded[bombsLinkedWithExplodedCount++] = { x, y + 1 };
						}

						if (x - 1 >= 0 && bBombExist[y][x - 1] && bombDirections[y][x - 1] == eDirecton::RIGHT)
						{
							bombsLinkedWithExploded[bombsLinkedWithExplodedCount++] = { x - 1, y };
						}

						if (y - 1 >= 0 && bBombExist[y - 1][x] && bombDirections[y - 1][x] == eDirecton::DOWN)
						{
							bombsLinkedWithExploded[bombsLinkedWithExplodedCount++] = { x, y - 1 };
						}
					}

					if (bombsLinkedWithExplodedCount == 0)
					{
						g_shouldExplodeBomb = false;
						checkBombMustGoDown = true;
					}

					for (uint32_t i = 0; i < bombsLinkedWithExplodedCount; ++i)
					{
						g_explodingBombs[i] = bombsLinkedWithExploded[i];
					}
					g_bombNotExplodedCount = bombsLinkedWithExplodedCount;
				} 
			}

			pDDraw->LockBackBuffer();
			{
				pDDraw->ClearScreen();
				pDDraw->DrawBitmap(0, 0, pBGImage->GetWidth(), pBGImage->GetHeight(), pBGImage->GetImage());
				pDDraw->DrawBitmap(BOMB_MAP_X, BOMB_MAP_Y, g_pBombMapImage->GetWidth(), g_pBombMapImage->GetHeight(), g_pBombMapImage->GetImage());

				for (size_t row = 0; row < ROW_BOMB_NUM; ++row)
				{
					for (size_t col = 0; col < COL_BOMB_NUM; ++col)
					{
						if (bBombExist[row][col])
						{
							eDirecton direction = bombDirections[row][col];
							pDDraw->DrawBitmapWithColorKey(BOMB_MAP_X + col * BOMB_IMAGE_SIZE, BOMB_MAP_Y + (row * BOMB_IMAGE_SIZE), BOMB_IMAGE_SIZE, BOMB_IMAGE_SIZE, pBombImage[(int32_t)direction]->GetImage(), pBombImage[0]->GetPixel(0, 0));
						}
					}
				}

				pDDraw->DrawBitmapWithColorKey(g_focusX, g_focusY, g_pFocusImage->GetWidth(), g_pFocusImage->GetHeight(), g_pFocusImage->GetImage(), g_pFocusImage->GetPixel(30, 30));
				pDDraw->DrawBitmapWithColorKey(fireX, fireY, g_pFireImage->GetWidth(), g_pFireImage->GetHeight(), g_pFireImage->GetImage(), g_pFireImage->GetPixel(0, 0));
			}
			pDDraw->UnlockBackBuffer();

			HDC hdc = pDDraw->GetDC();
			{
				SetBkMode(hdc, TRANSPARENT);

				COLORREF oldColor = GetTextColor(hdc);
				COLORREF color = 0x0000FF00;

				SetTextColor(hdc, color);

				RECT rt = { 0, 0, 80, 20 };

				DrawText(hdc, g_fpsString, -1, &rt, DT_LEFT);

				SetTextColor(hdc, oldColor);
			}
			pDDraw->ReleaseDC(hdc);

			pDDraw->Blt();

			UpdateFPS();

			int32_t fps;
			bool bFPSChanged = GetFPS(&fps);

			if (bFPSChanged)
			{
				wsprintf(g_fpsString, L"FPS: %u\n", fps);
			}

			// wsprintf(fpsString, L"FPS: %u\n", fps);
		}
	}

	if (pDDraw)
	{
		delete pDDraw;
		pDDraw = nullptr;
	}

	if (pBGImage)
	{
		delete pBGImage;
		pBGImage = nullptr;
	}

	delete pBombImage[0];
	pBombImage[0] = nullptr;
	delete pBombImage[1];
	pBombImage[1] = nullptr;
	delete pBombImage[2];
	pBombImage[2] = nullptr;
	delete pBombImage[3];
	pBombImage[3] = nullptr;

	delete g_pFocusImage;
	delete g_pBombMapImage;

	return (int)msg.wParam;
}



//
//  함수: MyRegisterClass()
//
//  용도: 창 클래스를 등록합니다.
//
ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style          = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc    = WndProc;
    wcex.cbClsExtra     = 0;
    wcex.cbWndExtra     = 0;
    wcex.hInstance      = hInstance;
    wcex.hIcon          = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_LINKEDBOMB));
    wcex.hCursor        = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground  = (HBRUSH)(COLOR_WINDOW+1);
    wcex.lpszMenuName   = MAKEINTRESOURCEW(IDC_LINKEDBOMB);
    wcex.lpszClassName  = szWindowClass;
    wcex.hIconSm        = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

//
//   함수: InitInstance(HINSTANCE, int)
//
//   용도: 인스턴스 핸들을 저장하고 주 창을 만듭니다.
//
//   주석:
//
//        이 함수를 통해 인스턴스 핸들을 전역 변수에 저장하고
//        주 프로그램 창을 만든 다음 표시합니다.
//
BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
   hInst = hInstance; // 인스턴스 핸들을 전역 변수에 저장합니다.

   HWND hWnd = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
	   CW_USEDEFAULT, 0, WINDOW_WIDTH, WINDOW_HEIGHT, nullptr, nullptr, hInstance, nullptr);

   if (!hWnd)
   {
      return FALSE;
   }

   g_hWnd = hWnd;

   ShowWindow(hWnd, nCmdShow);
   UpdateWindow(hWnd);

   return TRUE;
}

//
//  함수: WndProc(HWND, UINT, WPARAM, LPARAM)
//
//  용도: 주 창의 메시지를 처리합니다.
//
//  WM_COMMAND  - 애플리케이션 메뉴를 처리합니다.
//  WM_PAINT    - 주 창을 그립니다.
//  WM_DESTROY  - 종료 메시지를 게시하고 반환합니다.
//
//
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message)
	{
	case WM_COMMAND:
	{
		int wmId = LOWORD(wParam);
		// 메뉴 선택을 구문 분석합니다:
		switch (wmId)
		{
		case IDM_ABOUT:
			DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
			break;
		case IDM_EXIT:
			DestroyWindow(hWnd);
			break;
		default:
			return DefWindowProc(hWnd, message, wParam, lParam);
		}
	}
	break;
	case WM_PAINT:
	{
		PAINTSTRUCT ps;
		HDC hdc = BeginPaint(hWnd, &ps);
		// TODO: Add any drawing code that uses hdc here...
		EndPaint(hWnd, &ps);
	}
	break;
	case WM_MOVE:
	{
		if (pDDraw)
		{
			pDDraw->OnUpdateWindowPos();
		}
	}
	break;
	case WM_KEYDOWN:
	{
		switch (wParam)
		{
		case VK_UP:
		{
			if (g_focusY == g_focusStartY)
			{
				g_focusY = g_focusEndY;
				g_focusedBombRow = ROW_BOMB_NUM - 1;
			}
			else
			{
				g_focusY -= 64;
				--g_focusedBombRow;
			}
			break;
		}
		case VK_DOWN:
		{
			if (g_focusY == g_focusEndY)
			{
				g_focusY = g_focusStartY;
				g_focusedBombRow = 0;

			}
			else
			{
				g_focusY += 64;
				++g_focusedBombRow;

			}
			break;
		}
		case VK_RIGHT:
		{
			if (g_focusX == g_focusEndX)
			{
				g_focusX = g_focusStartX;
				g_focusedBombCol = 0;
			}
			else
			{
				g_focusX += 64;
				++g_focusedBombCol;
			}
			break;
		}
		case VK_LEFT:
		{
			if (g_focusX == g_focusStartX)
			{
				g_focusX = g_focusEndX;
				g_focusedBombCol = COL_BOMB_NUM - 1;
			}
			else
			{
				g_focusX -= 64;
				--g_focusedBombCol;
			}
			break;
		}
		case VK_SPACE:
		{
			if (bBombExist[g_focusedBombRow][g_focusedBombCol])
			{
				eDirecton* direction = &bombDirections[g_focusedBombRow][g_focusedBombCol];
				switch (*direction)
				{
				case eDirecton::RIGHT:
					*direction = eDirecton::DOWN;
					break;
				case eDirecton::DOWN:
					*direction = eDirecton::LEFT;
					break;
				case eDirecton::LEFT:
					*direction = eDirecton::UP;
					break;
				case eDirecton::UP:
					*direction = eDirecton::RIGHT;
					break;
				default:
					assert(false);
				}
			}
			break;
		}
		default:
			break;
		}
	}
	break;
	case WM_DESTROY:
		PostQuitMessage(0);
		g_shouldStop = true;
		break;


	default:
		return DefWindowProc(hWnd, message, wParam, lParam);
	}
	return 0;
}

// 정보 대화 상자의 메시지 처리기입니다.
INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}
