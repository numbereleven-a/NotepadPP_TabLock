#pragma once
#include <windows.h>

class NppCommandGuard {
public:
    bool Install(HWND npp, HWND scintillaMain, HWND scintillaSecond,
                 bool allowClipboard, bool allowSave) noexcept;
    void Remove() noexcept;
private:
    static LRESULT CALLBACK NppProc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR) noexcept;
    static LRESULT CALLBACK EditorProc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR) noexcept;
    static bool IsAllowedCommand(UINT command, bool allowClipboard, bool allowSave) noexcept;
    HWND npp_{};
    HWND main_{};
    HWND second_{};
    bool allowClipboard_{true};
    bool allowSave_{true};
    bool mainDragDropEnabled_{true};
    bool secondDragDropEnabled_{true};
};
