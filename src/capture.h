// src/capture.h
#pragma once

struct RawScreen
{
    unsigned char *pixels;
    int width;
    int height;
};

// Function promises
RawScreen CaptureScreenData();