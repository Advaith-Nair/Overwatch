#include <windows.h>
#include <iostream>

// We define a simple struct to hold data without using Raylib's "Image" type
// so we don't have to include raylib.h here.
struct RawScreenData
{
    int width;
    int height;
    unsigned char *pixels;
};

// We wrap this in extern "C" so main.cpp can find it easily
extern "C" RawScreenData CaptureDesktopNative()
{
    // 1. Get Screen Dimensions
    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);

    // 2. Setup GDI (Graphics Device Interface)
    HDC hdcScreen = GetDC(NULL);
    HDC hdcMem = CreateCompatibleDC(hdcScreen);
    HBITMAP hBitmap = CreateCompatibleBitmap(hdcScreen, screenWidth, screenHeight);
    SelectObject(hdcMem, hBitmap);

    // 3. Copy Pixels (BitBlt)
    BitBlt(hdcMem, 0, 0, screenWidth, screenHeight, hdcScreen, 0, 0, SRCCOPY);

    // 4. Prepare Data Header
    BITMAPINFOHEADER bi = {0};
    bi.biSize = sizeof(BITMAPINFOHEADER);
    bi.biWidth = screenWidth;
    bi.biHeight = -screenHeight; // Negative to flip correctly
    bi.biPlanes = 1;
    bi.biBitCount = 32;
    bi.biCompression = BI_RGB;

    // 5. Allocate Memory
    unsigned char *pixels = (unsigned char *)malloc(screenWidth * screenHeight * 4);

    // 6. Extract Raw Bits
    GetDIBits(hdcMem, hBitmap, 0, screenHeight, pixels, (BITMAPINFO *)&bi, DIB_RGB_COLORS);

    // 7. Fix Colors (Windows uses BGR, we want RGB)
    for (int i = 0; i < screenWidth * screenHeight * 4; i += 4)
    {
        unsigned char temp = pixels[i];
        pixels[i] = pixels[i + 2];
        pixels[i + 2] = temp;
    }

    // 8. Cleanup Windows Objects
    DeleteObject(hBitmap);
    DeleteDC(hdcMem);
    ReleaseDC(NULL, hdcScreen);

    // 9. Return raw data
    return {screenWidth, screenHeight, pixels};
}