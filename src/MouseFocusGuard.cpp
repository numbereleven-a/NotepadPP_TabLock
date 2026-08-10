#include "MouseFocusGuard.h"

MouseFocusGuard* MouseFocusGuard::active_ = nullptr;

bool MouseFocusGuard::Install(HWND protectedWindow) noexcept {
    if (thread_) return true;
    protectedWindow_ = protectedWindow;
    installSucceeded_ = false;
    readyEvent_ = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!readyEvent_) return false;
    thread_ = CreateThread(nullptr, 0, ThreadProc, this, 0, &threadId_);
    if (!thread_) {
        CloseHandle(readyEvent_);
        readyEvent_ = nullptr;
        return false;
    }
    WaitForSingleObject(readyEvent_, INFINITE);
    CloseHandle(readyEvent_);
    readyEvent_ = nullptr;
    if (!installSucceeded_) {
        WaitForSingleObject(thread_, INFINITE);
        CloseHandle(thread_);
        thread_ = nullptr;
        threadId_ = 0;
    }
    return installSucceeded_;
}

void MouseFocusGuard::Remove() noexcept {
    if (!thread_) return;
    PostThreadMessageW(threadId_, WM_QUIT, 0, 0);
    WaitForSingleObject(thread_, INFINITE);
    CloseHandle(thread_);
    thread_ = nullptr;
    threadId_ = 0;
    hook_ = nullptr;
    protectedWindow_ = nullptr;
}

DWORD WINAPI MouseFocusGuard::ThreadProc(void* parameter) noexcept {
    return static_cast<MouseFocusGuard*>(parameter)->Run();
}

DWORD MouseFocusGuard::Run() noexcept {
    MSG message{};
    PeekMessageW(&message, nullptr, WM_USER, WM_USER, PM_NOREMOVE);
    HMODULE module{};
    const BOOL modulePinned = GetModuleHandleExW(
        GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
        reinterpret_cast<LPCWSTR>(&HookProc), &module);
    active_ = this;
    hook_ = modulePinned ? SetWindowsHookExW(WH_MOUSE_LL, HookProc, module, 0) : nullptr;
    installSucceeded_ = hook_ != nullptr;
    SetEvent(readyEvent_);
    if (!installSucceeded_) {
        active_ = nullptr;
        return 1;
    }
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
    }
    if (hook_) UnhookWindowsHookEx(hook_);
    hook_ = nullptr;
    if (active_ == this) active_ = nullptr;
    return 0;
}

LRESULT CALLBACK MouseFocusGuard::HookProc(int code, WPARAM message, LPARAM lParam) noexcept {
    if (code == HC_ACTION && active_) {
        const bool click = message == WM_LBUTTONDOWN || message == WM_RBUTTONDOWN ||
            message == WM_MBUTTONDOWN || message == WM_XBUTTONDOWN || message == WM_MOUSEWHEEL ||
            message == WM_MOUSEHWHEEL;
        if (click) {
            RECT rect{};
            const auto& data = *reinterpret_cast<const MSLLHOOKSTRUCT*>(lParam);
            if (GetWindowRect(active_->protectedWindow_, &rect) && !PtInRect(&rect, data.pt)) return 1;
        }
    }
    return CallNextHookEx(nullptr, code, message, lParam);
}
