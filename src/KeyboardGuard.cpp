#include "KeyboardGuard.h"
#include "Messages.h"

KeyboardGuard* KeyboardGuard::active_ = nullptr;

bool KeyboardGuard::Install(HWND notificationWindow, DWORD escapeHoldMs, bool allowClipboard,
                            bool allowSave) noexcept {
    if (thread_) return true;
    notificationWindow_ = notificationWindow;
    holdMs_ = escapeHoldMs;
    allowClipboard_ = allowClipboard;
    allowSave_ = allowSave;
    installSucceeded_ = false;
    ResetState();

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

void KeyboardGuard::Remove() noexcept {
    if (!thread_) return;
    PostThreadMessageW(threadId_, WM_QUIT, 0, 0);
    WaitForSingleObject(thread_, INFINITE);
    CloseHandle(thread_);
    thread_ = nullptr;
    threadId_ = 0;
    hook_ = nullptr;
    notificationWindow_ = nullptr;
    ResetState();
}

DWORD WINAPI KeyboardGuard::ThreadProc(void* parameter) noexcept {
    return static_cast<KeyboardGuard*>(parameter)->Run();
}

DWORD KeyboardGuard::Run() noexcept {
    MSG message{};
    PeekMessageW(&message, nullptr, WM_USER, WM_USER, PM_NOREMOVE);

    HMODULE module{};
    const BOOL modulePinned = GetModuleHandleExW(
        GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
        reinterpret_cast<LPCWSTR>(&HookProc), &module);
    active_ = this;
    hook_ = modulePinned ? SetWindowsHookExW(WH_KEYBOARD_LL, HookProc, module, 0) : nullptr;
    installSucceeded_ = hook_ != nullptr;
    SetEvent(readyEvent_);
    if (!installSucceeded_) {
        active_ = nullptr;
        return 1;
    }

    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        if (message.message == WM_TIMER && message.wParam == escapeTimer_) {
            KillTimer(nullptr, escapeTimer_);
            escapeTimer_ = 0;
            if (escapeDown_ && GetTickCount64() - escapeDownAt_ >= holdMs_) PostUnlock();
        }
    }

    if (escapeTimer_) KillTimer(nullptr, escapeTimer_);
    escapeTimer_ = 0;
    if (hook_) UnhookWindowsHookEx(hook_);
    hook_ = nullptr;
    if (active_ == this) active_ = nullptr;
    return 0;
}

LRESULT CALLBACK KeyboardGuard::HookProc(int code, WPARAM message, LPARAM lParam) noexcept {
    if (code == HC_ACTION && active_) {
        const auto& key = *reinterpret_cast<const KBDLLHOOKSTRUCT*>(lParam);
        if (active_->ShouldBlock(message, key)) return 1;
    }
    return CallNextHookEx(nullptr, code, message, lParam);
}

void KeyboardGuard::ResetState() noexcept {
    escapeDownAt_ = 0;
    escapeTimer_ = 0;
    escapeDown_ = false;
    unlockPosted_ = false;
    leftCtrl_ = rightCtrl_ = false;
    leftAlt_ = rightAlt_ = false;
    leftShift_ = rightShift_ = false;
    keyPairs_.Reset();
}

void KeyboardGuard::PostUnlock() noexcept {
    if (unlockPosted_ || !IsWindow(notificationWindow_)) return;
    unlockPosted_ = true;
    PostMessageW(notificationWindow_, TABLOCK_WM_UNLOCK, 0, 0);
}

void KeyboardGuard::HandleEscape(bool down, bool up) noexcept {
    if (down && !escapeDown_) {
        escapeDown_ = true;
        unlockPosted_ = false;
        escapeDownAt_ = GetTickCount64();
        escapeTimer_ = SetTimer(nullptr, 0, holdMs_, nullptr);
    } else if (up) {
        if (escapeDown_ && GetTickCount64() - escapeDownAt_ >= holdMs_) PostUnlock();
        if (escapeTimer_) KillTimer(nullptr, escapeTimer_);
        escapeTimer_ = 0;
        escapeDown_ = false;
        escapeDownAt_ = 0;
    }
}

void KeyboardGuard::SetModifier(DWORD vkCode, bool down) noexcept {
    switch (vkCode) {
    case VK_LCONTROL: leftCtrl_ = down; break;
    case VK_RCONTROL: rightCtrl_ = down; break;
    case VK_CONTROL: leftCtrl_ = down; break;
    case VK_LMENU: leftAlt_ = down; break;
    case VK_RMENU: rightAlt_ = down; break;
    case VK_MENU: leftAlt_ = down; break;
    case VK_LSHIFT: leftShift_ = down; break;
    case VK_RSHIFT: rightShift_ = down; break;
    case VK_SHIFT: leftShift_ = down; break;
    default: break;
    }
}

bool KeyboardGuard::ShouldBlock(WPARAM message, const KBDLLHOOKSTRUCT& key) noexcept {
    const bool down = message == WM_KEYDOWN || message == WM_SYSKEYDOWN;
    const bool up = message == WM_KEYUP || message == WM_SYSKEYUP;
    if (!down && !up) return false;

    if (key.vkCode == VK_ESCAPE) {
        HandleEscape(down, up);
        return true;
    }

    if (down) {
        SetModifier(key.vkCode, true);
        const InputPolicy::Modifiers modifiers{
            leftCtrl_ || rightCtrl_, leftAlt_ || rightAlt_, leftShift_ || rightShift_, rightAlt_};
        return keyPairs_.Begin(key.vkCode, InputPolicy::ShouldBlockInitial(
            key.vkCode, modifiers, allowClipboard_, allowSave_));
    }

    const bool blocked = keyPairs_.End(key.vkCode);
    SetModifier(key.vkCode, false);
    return blocked;
}
