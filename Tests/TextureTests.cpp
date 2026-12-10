#ifndef UNICODE
#define UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <iostream>
#include "API/GraphicsDGL.h"
#include "API/Textures.h"



using namespace DGL;



namespace {
    constexpr int WindowWidth = 640;
    constexpr int WindowHeight = 480;
    constexpr int OriginCoord = 0;
    constexpr DWORD FrameDelayMs = 15;
    constexpr WORD PlaneCount = 1;
    constexpr WORD BitsPerPixel = 31 + 1;
    constexpr WPARAM QuitKeyCode = 'Q';
    constexpr uint8_t ClearRed = 20;
    constexpr uint8_t ClearGreen = 20;
    constexpr uint8_t ClearBlue = 30;
    constexpr uint8_t FullAlpha = 255;
    constexpr int ExitSuccess = 0;
    constexpr int ExitFailure = 1;

    bool IsRunning = true;

    // Handles Win32 window events and updates the running state.
    LRESULT CALLBACK WindowProc(HWND WindowHandle, UINT Message, WPARAM WParam, LPARAM LParam) {
        switch (Message) {
            case WM_CLOSE:
            case WM_DESTROY:
                IsRunning = false;
                PostQuitMessage(ExitSuccess);
                return ExitSuccess;

            case WM_KEYDOWN:
                if (WParam == VK_ESCAPE || WParam == QuitKeyCode) {
                    IsRunning = false;
                    PostQuitMessage(ExitSuccess);
                }
                return ExitSuccess;

            default:
                return DefWindowProc(WindowHandle, Message, WParam, LParam);
        }
    }
}

int main() {
    const char* ImagePath = "Tests/test.jpg";
    if (!LoadTexture(ImagePath)) {
        std::cerr << "Failed to load test texture." << std::endl;
        return ExitFailure;
    }

    // Registers the Win32 window class.
    HINSTANCE InstanceHandle = GetModuleHandle(nullptr);
    const wchar_t* WindowClassName = L"DGLTextureTestWindowClass";
    WNDCLASSW WindowClass = {};
    WindowClass.lpfnWndProc = WindowProc;
    WindowClass.hInstance = InstanceHandle;
    WindowClass.lpszClassName = WindowClassName;
    WindowClass.hCursor = LoadCursor(nullptr, IDC_ARROW);

    if (!RegisterClassW(&WindowClass)) {
        std::cerr << "Failed to register Win32 window class." << std::endl;
        FreeTexture(ImagePath);
        return ExitFailure;
    }

    // Computes outer window dimensions so the client area matches the framebuffer.
    RECT ClientRect = {OriginCoord, OriginCoord, WindowWidth, WindowHeight};
    DWORD WindowStyle = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    AdjustWindowRect(&ClientRect, WindowStyle, FALSE);
    int OuterWidth = ClientRect.right - ClientRect.left;
    int OuterHeight = ClientRect.bottom - ClientRect.top;

    // Creates and shows the Win32 window.
    HWND WindowHandle = CreateWindowExW(
        OriginCoord,
        WindowClassName,
        L"DGL Texture Test",
        WindowStyle,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        OuterWidth,
        OuterHeight,
        nullptr,
        nullptr,
        InstanceHandle,
        nullptr
    );

    if (!WindowHandle) {
        std::cerr << "Failed to create Win32 window." << std::endl;
        FreeTexture(ImagePath);
        return ExitFailure;
    }

    ShowWindow(WindowHandle, SW_SHOW);
    UpdateWindow(WindowHandle);

    // Initialises the DGL graphics context.
    GraphicsContext* GraphicsCtx = GraphicsInit(WindowWidth, WindowHeight);
    if (!GraphicsCtx) {
        std::cerr << "Failed to initialize graphics context." << std::endl;
        DestroyWindow(WindowHandle);
        FreeTexture(ImagePath);
        return ExitFailure;
    }

    // Configures a top-down 32-bit ARGB bitmap header matching the DGL framebuffer.
    BITMAPINFO BitmapInfo = {};
    BitmapInfo.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    BitmapInfo.bmiHeader.biWidth = GraphicsGetFramebufferWidth(GraphicsCtx);
    BitmapInfo.bmiHeader.biHeight = -GraphicsGetFramebufferHeight(GraphicsCtx);
    BitmapInfo.bmiHeader.biPlanes = PlaneCount;
    BitmapInfo.bmiHeader.biBitCount = BitsPerPixel;
    BitmapInfo.bmiHeader.biCompression = BI_RGB;

    HDC DeviceContext = GetDC(WindowHandle);
    MSG Message = {};

    // Draws the texture once scaled to the window size and displays it until the window closes.
    GraphicsClear(GraphicsCtx, {ClearRed, ClearGreen, ClearBlue, FullAlpha});
    RenderTexture(GraphicsCtx, ImagePath, OriginCoord, OriginCoord, WindowWidth, WindowHeight);

    while (IsRunning) {
        while (PeekMessageW(&Message, nullptr, OriginCoord, OriginCoord, PM_REMOVE)) {
            if (Message.message == WM_QUIT) {
                IsRunning = false;
            }
            TranslateMessage(&Message);
            DispatchMessageW(&Message);
        }

        StretchDIBits(
            DeviceContext,
            OriginCoord,
            OriginCoord,
            WindowWidth,
            WindowHeight,
            OriginCoord,
            OriginCoord,
            WindowWidth,
            WindowHeight,
            GraphicsGetFramebufferData(GraphicsCtx),
            &BitmapInfo,
            DIB_RGB_COLORS,
            SRCCOPY
        );

        Sleep(FrameDelayMs);
    }

    // Releases Win32, texture, and DGL resources.
    ReleaseDC(WindowHandle, DeviceContext);
    FreeTexture(ImagePath);
    GraphicsShutdown(GraphicsCtx);
    DestroyWindow(WindowHandle);

    return ExitSuccess;
}
