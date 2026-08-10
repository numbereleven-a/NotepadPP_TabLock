#pragma once
#include <windows.h>

class MouseFocusGuard {
public:
    bool Install(HWND protectedWindow) noexcept;
    void Remove() noexcept;
private:
    static DWORD WINAPI ThreadProc(void* parameter) noexcept;
    DWORD Run() noexcept;
    static LRESULT CALLBACK HookProc(int code, WPARAM message, LPARAM lParam) noexcept;
    HANDLE thread_{};
    HANDLE readyEvent_{};
    DWORD threadId_{};
    HHOOK hook_{};
    HWND protectedWindow_{};
    bool installSucceeded_{};
    static MouseFocusGuard* active_;
};
