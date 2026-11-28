#include <windows.h>

static int WIDTH, HEIGHT, DELAY, lastTick=0;
BOOL (*CLICK)(int,int,int) = NULL;

static HWND hwnd = NULL;
static HBITMAP bitmap = NULL;
static HDC memoryDC = NULL;

static BITMAPINFO bitmapInfo;
static unsigned long *bitmapPixels;

static int CreateBitmapSurface(void) {
    ZeroMemory(&bitmapInfo, sizeof(bitmapInfo));
    bitmapInfo.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bitmapInfo.bmiHeader.biWidth = WIDTH;
    bitmapInfo.bmiHeader.biHeight = -HEIGHT;
    bitmapInfo.bmiHeader.biPlanes = 1;
    bitmapInfo.bmiHeader.biBitCount = 32;
    bitmapInfo.bmiHeader.biCompression = BI_RGB;
    bitmap = CreateDIBSection(NULL, &bitmapInfo, DIB_RGB_COLORS, NULL, NULL, 0);
    if (!bitmap) return 0;
    memoryDC = CreateCompatibleDC(NULL);
    if (!memoryDC) {
        DeleteObject(bitmap);
        return 0;
    }
    if (!SelectObject(memoryDC, bitmap)) {
        DeleteDC(memoryDC);
        DeleteObject(bitmap);
        return 0;
    }
	
	DIBSECTION ds;
    if (GetObject(bitmap, sizeof(DIBSECTION), &ds) != sizeof(DIBSECTION)) return 0;
    bitmapPixels = (unsigned long *)ds.dsBm.bmBits;
    return 1;
}

static void DestroyBitmapSurface(void) {
    DeleteDC(memoryDC);
    DeleteObject(bitmap);
}

static void SwitchFullscreen() {
	static RECT rect;
	static int fullscreen = 0;

    if (fullscreen = !fullscreen) {
		GetWindowRect(hwnd, &rect);	//remember last window position
        SetWindowLong(hwnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);
        SetWindowPos(hwnd, HWND_TOP, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), SWP_FRAMECHANGED | SWP_SHOWWINDOW);
    } else {
        SetWindowLong(hwnd, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE);
        SetWindowPos(hwnd, NULL, rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top, SWP_FRAMECHANGED | SWP_NOZORDER | SWP_SHOWWINDOW);
    }
}

static void RenderFrame(void) {
    HDC hdc;
    RECT client;
    int width, height;

    hdc = GetDC(hwnd);
    GetClientRect(hwnd, &client);

    width = client.right - client.left;
    height = client.bottom - client.top;

    SetStretchBltMode(hdc, COLORONCOLOR);
    StretchBlt(hdc, 0, 0, width, height, memoryDC, 0, 0, WIDTH, HEIGHT, SRCCOPY);
	
    ReleaseDC(hwnd, hdc);
}

static BOOL ProcessClick(int x, int y, int button) {
    RECT rect;
    GetClientRect(hwnd, &rect);

    int clientWidth = rect.right - rect.left;
    int clientHeight = rect.bottom - rect.top;
    int imageX = x * WIDTH / clientWidth;
    int imageY = y * HEIGHT / clientHeight;

    return CLICK && CLICK(imageX,imageY,button);
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_KEYDOWN: {
            if (wParam == VK_ESCAPE) {
                PostQuitMessage(0);
                return 0;
            }
            if (wParam == VK_RETURN) {
                if ((lParam & 0x40000000L) == 0) SwitchFullscreen();
                return 0;
            }
            break;
        }
        case WM_LBUTTONDOWN: {
            int x = (int)(short)LOWORD(lParam);
            int y = (int)(short)HIWORD(lParam);
            ProcessClick(x, y, 1);
            return 0;
        }
		case WM_RBUTTONDOWN: {
            int x = (int)(short)LOWORD(lParam);
            int y = (int)(short)HIWORD(lParam);
            ProcessClick(x, y, 2);
            return 0;
        }
        case WM_ERASEBKGND:
            return 1;
		case WM_SIZING:
			RenderFrame();
			return 1;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProc(hwnd, message, wParam, lParam);
}

int frameGDIwin() {
	int running = 1;
	MSG msg;
	while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
		if (msg.message == WM_QUIT) {running = 0; break;}
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}
	if (running) {
		if (DELAY) {
			unsigned int framedelay=DELAY+lastTick-(lastTick=GetTickCount());
			if (framedelay && framedelay<=DELAY) Sleep(framedelay-1);
		}
		RenderFrame();
	} else {
		DestroyBitmapSurface();
		if (IsWindow(hwnd)) DestroyWindow(hwnd);
	}
	return running;
}

unsigned long* startGDIwin(int width, int height, int delay, char* name, BOOL (*click)(int,int,int)) {
    WNDCLASS wc;
	WIDTH = width; HEIGHT = height; DELAY = delay; CLICK = click;

    ZeroMemory(&wc, sizeof(wc));

    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = GetModuleHandle(NULL);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = "GDI_GRAPHICS_WINDOW";

    if (!RegisterClass(&wc)) return 0;

	RECT rect = {0,0,WIDTH,HEIGHT};
	AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);
    hwnd = CreateWindow(wc.lpszClassName, name, WS_OVERLAPPEDWINDOW | WS_VISIBLE, 100, 100, rect.right - rect.left, rect.bottom - rect.top, NULL, NULL, wc.hInstance, NULL);

    if (!hwnd) return 0;
    if (!CreateBitmapSurface()) {
        DestroyWindow(hwnd);
        return 0;
    }
    ShowWindow(hwnd, WS_VISIBLE);
    UpdateWindow(hwnd);
    return bitmapPixels;
}
