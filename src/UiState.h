#pragma once
#include <windows.h>

class UiState {
public:
    bool CaptureAndApply(HWND nppHandle);
    void Restore() noexcept;
    void KeepFullscreenTopmost(bool forceFrameChange = false) const noexcept;
    bool IsCaptured() const noexcept { return captured_; }
private:
    HWND hwnd_{};
    LONG_PTR style_{};
    LONG_PTR exStyle_{};
    WINDOWPLACEMENT placement_{};
    RECT rect_{};
    bool tabsHidden_{};
    bool toolbarHidden_{};
    bool menuHidden_{};
    bool statusHidden_{};
    bool captured_{};
};
