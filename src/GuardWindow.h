#pragma once
#include <windows.h>

class GuardWindow {
public:
    using Callback = void (*)(void*, UINT, WPARAM, LPARAM) noexcept;

    bool Create(Callback callback, void* context) noexcept;
    void Destroy() noexcept;
    HWND Handle() const noexcept { return hwnd_; }
private:
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) noexcept;
    HWND hwnd_{};
    Callback callback_{};
    void* context_{};
};
