#ifndef UNICODE
#define UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <iostream>
#include "API/GraphicsDGL.h"


using namespace DGL;


namespace {
    constexpr int WindowWidth = 640;
    constexpr int WindowHeight = 480;
    constexpr int OriginCoord = 0;
    constexpr int FirstScanLine = 0;
    constexpr DWORD FrameDelayMs = 15;
    constexpr WORD PlaneCount = 1;
    constexpr WORD BitsPerPixel = 31 + 1;
    constexpr WPARAM QuitKeyCode = 'Q';
    constexpr int ClearRed = 20;
    constexpr int ClearGreen = 20;
    constexpr int ClearBlue = 30;
    constexpr int MaxAlpha = 255;
    constexpr int RectLeft = 50;
    constexpr int RectTop = 50;
    constexpr int RectRight = 250;
    constexpr int RectBottom = 190;
    constexpr int CircleCenterX = 450;
    constexpr int CircleCenterY = 240;
    constexpr int CircleRadius = 90;
    constexpr int TriangleTopX = 150;
    constexpr int TriangleTopY = 250;
    constexpr int TriangleLeftX = 50;
    constexpr int TriangleRightX = 250;
    constexpr int TriangleBottomY = 430;
    constexpr int ColorHigh = 255;
    constexpr int ColorMid = 150;
    constexpr int ColorLow = 50;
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
    // Register the Win32 window class.
    HINSTANCE InstanceHandle = GetModuleHandle(nullptr);
    const wchar_t* WindowClassName = L"DGLWindowClass";
    WNDCLASSW WindowClass = {};
    WindowClass.lpfnWndProc = WindowProc;
    WindowClass.hInstance = InstanceHandle;
    WindowClass.lpszClassName = WindowClassName;
    WindowClass.hCursor = LoadCursor(nullptr, IDC_ARROW);

    if (!RegisterClassW(&WindowClass)) {
        std::cerr << "Failed to register Win32 window class." << std::endl;
        return ExitFailure;
    }

    // Compute the outer window size so the client area matches the framebuffer.
    RECT ClientRect = {OriginCoord, OriginCoord, WindowWidth, WindowHeight};
    DWORD WindowStyle = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    AdjustWindowRect(&ClientRect, WindowStyle, FALSE);
    int OuterWidth = ClientRect.right - ClientRect.left;
    int OuterHeight = ClientRect.bottom - ClientRect.top;

    // Create and display the window.
    HWND WindowHandle = CreateWindowExW(
        OriginCoord,
        WindowClassName,
        L"My DGL Graphics",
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
        return ExitFailure;
    }

    ShowWindow(WindowHandle, SW_SHOW);
    UpdateWindow(WindowHandle);

    // Initialize the DGL graphics context.
    GraphicsContext* GraphicsCtx = GraphicsInit(WindowWidth, WindowHeight);
    if (!GraphicsCtx) {
        std::cerr << "Failed to initialize graphics library." << std::endl;
        DestroyWindow(WindowHandle);
        return ExitFailure;
    }

    // Configure a top-down 32-bit ARGB bitmap header matching the DGL framebuffer.
    BITMAPINFO BitmapInfo = {};
    BitmapInfo.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    BitmapInfo.bmiHeader.biWidth = GraphicsGetFramebufferWidth(GraphicsCtx);
    BitmapInfo.bmiHeader.biHeight = -GraphicsGetFramebufferHeight(GraphicsCtx);
    BitmapInfo.bmiHeader.biPlanes = PlaneCount;
    BitmapInfo.bmiHeader.biBitCount = BitsPerPixel;
    BitmapInfo.bmiHeader.biCompression = BI_RGB;

    HDC DeviceContext = GetDC(WindowHandle);
    MSG Message = {};

    // Run the main event and render loop.
    while (IsRunning) {
        while (PeekMessageW(&Message, nullptr, OriginCoord, OriginCoord, PM_REMOVE)) {
            if (Message.message == WM_QUIT) {
                IsRunning = false;
            }
            TranslateMessage(&Message);
            DispatchMessageW(&Message);
        }

        // Draw frame using DGL API.
        GraphicsClear(GraphicsCtx, {ClearRed, ClearGreen, ClearBlue, MaxAlpha});
        GraphicsDrawRect(
            GraphicsCtx,
            {RectLeft, RectTop},
            {RectRight, RectTop},
            {RectLeft, RectBottom},
            {RectRight, RectBottom},
            {ColorHigh, ColorHigh, ColorHigh, MaxAlpha},
            {ColorLow, ColorMid, ColorHigh, MaxAlpha}
        );
        GraphicsDrawCircle(
            GraphicsCtx,
            {CircleCenterX, CircleCenterY},
            CircleRadius,
            {ColorHigh, ColorHigh, ColorHigh, MaxAlpha},
            {ColorHigh, ColorLow, ColorMid, MaxAlpha}
        );
        GraphicsDrawTriangle(
            GraphicsCtx,
            {TriangleTopX, TriangleTopY},
            {TriangleLeftX, TriangleBottomY},
            {TriangleRightX, TriangleBottomY},
            {ColorHigh, ColorHigh, ColorHigh, MaxAlpha},
            {ColorLow, ColorHigh, ColorMid, MaxAlpha}
        );

        // Present the framebuffer directly to the Win32 window.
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

    // Release Win32 and DGL resources.
    ReleaseDC(WindowHandle, DeviceContext);
    GraphicsShutdown(GraphicsCtx);
    DestroyWindow(WindowHandle);

    return ExitSuccess;
}
