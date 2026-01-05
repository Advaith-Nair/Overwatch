#include "daemon.h"
#include <windows.h>
#include <iostream>

bool wakeSignal = false;
HHOOK hKeyboardHook = NULL;
long long lastCapsPress = 0;

LRESULT CALLBACK LowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam)
{
    if (nCode == HC_ACTION)
    {
        if (wParam == WM_KEYDOWN)
        {
            KBDLLHOOKSTRUCT *pKey = (KBDLLHOOKSTRUCT *)lParam;
            if (pKey->vkCode == VK_CAPITAL)
            {
                long long now = GetTickCount64();
                if (now - lastCapsPress < 400)
                {
                    wakeSignal = true;
                }
                lastCapsPress = now;
            }
        }
    }
    return CallNextHookEx(hKeyboardHook, nCode, wParam, lParam);
}

void InitDaemon()
{
    hKeyboardHook = SetWindowsHookEx(WH_KEYBOARD_LL, LowLevelKeyboardProc, GetModuleHandle(NULL), 0);
    if (!hKeyboardHook)
    {
        std::cout << ">> DAEMON ERROR: Failed to install hook." << std::endl;
    }
    else
    {
        std::cout << ">> DAEMON: Hook Installed. Double-tap CapsLock to wake." << std::endl;
    }
}

// New Function: Handles the dirty Windows cleanup
void CleanupDaemon()
{
    if (hKeyboardHook)
    {
        UnhookWindowsHookEx(hKeyboardHook);
        hKeyboardHook = NULL;
        std::cout << ">> DAEMON: Hook Removed." << std::endl;
    }
}