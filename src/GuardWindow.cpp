#include "GuardWindow.h"

namespace {
constexpr wchar_t kGuardWindowClass[] = L"TabLock.GuardWindow.1";
}

bool GuardWindow::Create(Callback callback, void* context) noexcept {
    if (hwnd_) return true;
    callback_ = callback;
    context_ = context;

    HMODULE module{};
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                            GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCWSTR>(&WindowProc), &module)) return false;
    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.hInstance = module;
    windowClass.lpfnWndProc = WindowProc;
    windowClass.lpszClassName = kGuardWindowClass;
    if (!RegisterClassExW(&windowClass) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return false;

    hwnd_ = CreateWindowExW(0, kGuardWindowClass, L"", 0, 0, 0, 0, 0, HWND_MESSAGE,
                            nullptr, module, this);
    if (!hwnd_) {
        callback_ = nullptr;
        context_ = nullptr;
    }
    return hwnd_ != nullptr;
}

void GuardWindow::Destroy() noexcept {
    if (hwnd_ && IsWindow(hwnd_)) DestroyWindow(hwnd_);
    hwnd_ = nullptr;
    callback_ = nullptr;
    context_ = nullptr;
}

LRESULT CALLBACK GuardWindow::WindowProc(HWND hwnd, UINT message, WPARAM wParam,
                                         LPARAM lParam) noexcept {
    auto* self = reinterpret_cast<GuardWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (message == WM_NCCREATE) {
        const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lParam);
        self = static_cast<GuardWindow*>(create->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    }
    if (self && self->callback_) self->callback_(self->context_, message, wParam, lParam);
    if (message == WM_NCDESTROY) SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
    return DefWindowProcW(hwnd, message, wParam, lParam);
}
