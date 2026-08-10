#pragma once
#include <windows.h>
#include <string>

struct Config {
    DWORD escapeHoldMs = 5000;
    bool autoSave = true;
    DWORD autoSaveIntervalMs = 5000;
    bool allowClipboard = true;
    bool debugLog = false;

    static Config Load(HWND nppHandle);
    static std::wstring ConfigPath(HWND nppHandle);
};
