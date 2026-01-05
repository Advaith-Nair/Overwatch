// FORCE GUI MODE: This hides the black console window
#pragma comment(linker, "/SUBSYSTEM:windows /ENTRY:mainCRTStartup")

#include "raylib.h"
#include <iostream>
#include <filesystem>
#include <vector>
#include "brain.h"
#include "daemon.h"
#include "ocr.h"

// --- IMPORTS ---
struct RawScreenData
{
    int width;
    int height;
    unsigned char *pixels;
};
extern "C" RawScreenData CaptureDesktopNative();

// --- STATE MANAGEMENT ---
enum AppState
{
    STATE_SLEEP,  // Hidden, waiting for hotkey
    STATE_SNIPER, // Visible, freezing screen
    STATE_RESULT  // Showing card
};

// --- HELPER: Word Wrap ---
std::vector<std::string> WrapText(std::string text, int maxWidth, int fontSize)
{
    std::vector<std::string> lines;
    std::string currentLine = "";
    std::string word = "";
    for (char c : text)
    {
        if (c == ' ' || c == '\n')
        {
            int width = MeasureText((currentLine + word).c_str(), fontSize);
            if (width > maxWidth || c == '\n')
            {
                lines.push_back(currentLine);
                currentLine = word + " ";
            }
            else
            {
                currentLine += word + " ";
            }
            word = "";
        }
        else
        {
            word += c;
        }
    }
    lines.push_back(currentLine + word);
    return lines;
}

// --- HELPER: Save Selection ---
void SaveSelection(Image fullScreenImage, Rectangle rect)
{
    if (rect.width <= 0 || rect.height <= 0)
        return;
    Rectangle cropRect = {rect.x, rect.y, rect.width, rect.height};
    Image cropped = ImageFromImage(fullScreenImage, cropRect);
    ExportImage(cropped, "target.png");
    UnloadImage(cropped);
}

// --- MAIN DAEMON LOOP ---
int main()
{
    // 1. Initialize Daemon Hook
    InitDaemon();

    // 2. Setup Window (Start Hidden)
    int screenWidth = GetMonitorWidth(0);
    int screenHeight = GetMonitorHeight(0);

    SetConfigFlags(FLAG_WINDOW_UNDECORATED | FLAG_WINDOW_TOPMOST | FLAG_WINDOW_TRANSPARENT | FLAG_WINDOW_HIDDEN);
    InitWindow(screenWidth, screenHeight, "OVERWATCH_DAEMON");
    SetWindowPosition(0, 0);
    SetTargetFPS(60);

    // 3. Setup Shader (Scanner Beam) - Optional
    Shader scannerShader = {0};
    int timeLoc = 0;
    if (std::filesystem::exists("resources/scanner.fs"))
    {
        scannerShader = LoadShader(0, "resources/scanner.fs");
        timeLoc = GetShaderLocation(scannerShader, "time");
    }

    // 4. State Variables
    AppState currentState = STATE_SLEEP;

    // Graphics Assets
    Image desktopImg = {0};
    Texture2D desktopTexture = {0};

    // Logic Variables
    Vector2 startPos = {-1, -1};
    Vector2 currentPos = {-1, -1};
    bool isSelecting = false;
    Rectangle selectionRect = {0, 0, 0, 0};

    std::string detectedText = "";
    Rectangle cardRect = {0, 0, 400, 200};

    while (!WindowShouldClose())
    {

        // --- 1. SLEEP STATE ---
        if (currentState == STATE_SLEEP)
        {
            if (wakeSignal)
            {
                // Capture Fresh Screen
                RawScreenData raw = CaptureDesktopNative();
                desktopImg = {
                    .data = raw.pixels,
                    .width = raw.width,
                    .height = raw.height,
                    .mipmaps = 1,
                    .format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
                desktopTexture = LoadTextureFromImage(desktopImg);

                // Show Window
                ClearWindowState(FLAG_WINDOW_HIDDEN);

                // Reset State
                wakeSignal = false;
                selectionRect = {0, 0, 0, 0};
                detectedText = "";
                currentState = STATE_SNIPER;
            }

            // Sleep to save CPU
            WaitTime(0.05);
            PollInputEvents();
            continue;
        }

        // --- 2. ACTIVE STATES ---
        // Update Shader Time
        float time = (float)GetTime();
        if (scannerShader.id != 0)
        {
            SetShaderValue(scannerShader, timeLoc, &time, SHADER_UNIFORM_FLOAT);
        }

        Vector2 mousePos = GetMousePosition();

        if (currentState == STATE_SNIPER)
        {
            // Right-click to cancel
            if (IsMouseButtonPressed(MOUSE_RIGHT_BUTTON))
            {
                UnloadTexture(desktopTexture);
                UnloadImage(desktopImg);
                SetWindowState(FLAG_WINDOW_HIDDEN);
                currentState = STATE_SLEEP;
            }

            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
            {
                startPos = mousePos;
                isSelecting = true;
            }
            if (isSelecting)
            {
                currentPos = mousePos;
                selectionRect.x = (startPos.x < currentPos.x) ? startPos.x : currentPos.x;
                selectionRect.y = (startPos.y < currentPos.y) ? startPos.y : currentPos.y;
                selectionRect.width = fabs(currentPos.x - startPos.x);
                selectionRect.height = fabs(currentPos.y - startPos.y);
            }
            if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
            {
                isSelecting = false;
                if (selectionRect.width > 10 && selectionRect.height > 10)
                {
                    SaveSelection(desktopImg, selectionRect);

                    // Call the Brain
                    std::string response = AskAI(TextFromImageFile(std::filesystem::current_path() / "target.png").c_str());
                    detectedText = response;

                    // Position Card
                    cardRect.x = selectionRect.x + selectionRect.width + 20;
                    cardRect.y = selectionRect.y;
                    if (cardRect.x + cardRect.width > screenWidth)
                        cardRect.x = selectionRect.x - cardRect.width - 20;

                    currentState = STATE_RESULT;
                }
            }
        }
        else if (currentState == STATE_RESULT)
        {
            // Click to dismiss
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) || IsMouseButtonPressed(MOUSE_RIGHT_BUTTON))
            {
                UnloadTexture(desktopTexture);
                UnloadImage(desktopImg);
                SetWindowState(FLAG_WINDOW_HIDDEN);
                currentState = STATE_SLEEP;
            }
        }

        // --- DRAWING ---
        BeginDrawing();
        ClearBackground(BLANK);

        DrawTexture(desktopTexture, 0, 0, WHITE);
        DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.5f));

        if (selectionRect.width > 0)
        {
            // 1. Draw clear content
            DrawTexturePro(desktopTexture, selectionRect, selectionRect, {0, 0}, 0.0f, WHITE);

            // 2. Draw Border
            DrawRectangleLinesEx(selectionRect, 2.0f, SKYBLUE);

            // 3. Draw Shader Beam (if loaded and selecting)
            if (currentState == STATE_SNIPER && scannerShader.id != 0)
            {
                BeginShaderMode(scannerShader);
                DrawRectangleRec(selectionRect, BLANK);
                EndShaderMode();
            }
        }

        if (currentState == STATE_RESULT)
        {
            DrawRectangleRec(cardRect, Fade(BLACK, 0.85f));
            DrawRectangleLinesEx(cardRect, 1.0f, WHITE);
            DrawRectangle((int)cardRect.x, (int)cardRect.y, (int)cardRect.width, 30, Fade(WHITE, 0.1f));
            DrawText("OVERWATCH // DAEMON", (int)cardRect.x + 10, (int)cardRect.y + 8, 10, SKYBLUE);

            int margin = 15;
            int yOffset = 40;
            int fontSize = 20;
            auto lines = WrapText(detectedText, (int)cardRect.width - (margin * 2), fontSize);

            float requiredHeight = (float)(yOffset + (lines.size() * 25) + margin);
            if (requiredHeight > cardRect.height)
                cardRect.height = requiredHeight;

            for (const auto &line : lines)
            {
                DrawText(line.c_str(), (int)cardRect.x + margin, (int)cardRect.y + yOffset, fontSize, WHITE);
                yOffset += 25;
            }
        }
        EndDrawing();
    }

    // Cleanup
    if (desktopTexture.id != 0)
        UnloadTexture(desktopTexture);
    if (desktopImg.data != nullptr)
        UnloadImage(desktopImg);
    if (scannerShader.id != 0)
        UnloadShader(scannerShader);

    CloseWindow();
    CleanupDaemon();

    return 0;
}