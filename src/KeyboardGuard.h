#pragma once
#include <windows.h>
#include "InputPolicy.h"

class KeyboardGuard {
public:
    bool Install(HWND notificationWindow, DWORD escapeHoldMs, bool allowClipboard,
                 bool allowSave) noexcept;
    void Remove() noexcept;
private:
    static DWORD WINAPI ThreadProc(void* parameter) noexcept;
    DWORD Run() noexcept;
    static LRESULT CALLBACK HookProc(int code, WPARAM wParam, LPARAM lParam) noexcept;
    bool ShouldBlock(WPARAM message, const KBDLLHOOKSTRUCT& key) noexcept;
    void SetModifier(DWORD vkCode, bool down) noexcept;
    void HandleEscape(bool down, bool up) noexcept;
    void PostUnlock() noexcept;
    void ResetState() noexcept;

    HANDLE thread_{};
    HANDLE readyEvent_{};
    DWORD threadId_{};
    HHOOK hook_{};
    HWND notificationWindow_{};
    DWORD holdMs_{5000};
    ULONGLONG escapeDownAt_{};
    UINT_PTR escapeTimer_{};
    bool escapeDown_{};
    bool unlockPosted_{};
    bool allowClipboard_{true};
    bool allowSave_{true};
    bool installSucceeded_{};
    bool leftCtrl_{};
    bool rightCtrl_{};
    bool leftAlt_{};
    bool rightAlt_{};
    bool leftShift_{};
    bool rightShift_{};
    InputPolicy::KeyPairTracker keyPairs_{};
    static KeyboardGuard* active_;
};
