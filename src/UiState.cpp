#include "UiState.h"
#include "../include/Notepad_plus_msgs.h"

bool UiState::CaptureAndApply(HWND nppHandle) {
    if (captured_ || !IsWindow(nppHandle)) return false;
    hwnd_ = nppHandle;
    style_ = GetWindowLongPtrW(hwnd_, GWL_STYLE);
    exStyle_ = GetWindowLongPtrW(hwnd_, GWL_EXSTYLE);
    placement_.length = sizeof(placement_);
    if (!GetWindowPlacement(hwnd_, &placement_) || !GetWindowRect(hwnd_, &rect_)) return false;
    tabsHidden_ = SendMessageW(hwnd_, NPPM_ISTABBARHIDDEN, 0, 0) != 0;
    toolbarHidden_ = SendMessageW(hwnd_, NPPM_ISTOOLBARHIDDEN, 0, 0) != 0;
    menuHidden_ = SendMessageW(hwnd_, NPPM_ISMENUHIDDEN, 0, 0) != 0;
    statusHidden_ = SendMessageW(hwnd_, NPPM_ISSTATUSBARHIDDEN, 0, 0) != 0;
    captured_ = true;

    SendMessageW(hwnd_, NPPM_HIDETABBAR, 0, TRUE);
    SendMessageW(hwnd_, NPPM_HIDETOOLBAR, 0, TRUE);
    SendMessageW(hwnd_, NPPM_HIDEMENU, 0, TRUE);
    SendMessageW(hwnd_, NPPM_HIDESTATUSBAR, 0, TRUE);

    const LONG_PTR lockedStyle = (style_ & ~(WS_CAPTION | WS_THICKFRAME | WS_SYSMENU |
        WS_MINIMIZEBOX | WS_MAXIMIZEBOX)) | WS_POPUP;
    SetWindowLongPtrW(hwnd_, GWL_STYLE, lockedStyle);
    SetWindowLongPtrW(hwnd_, GWL_EXSTYLE, exStyle_ & ~WS_EX_TOOLWINDOW);
    KeepFullscreenTopmost(true);
    return true;
}

void UiState::KeepFullscreenTopmost(bool forceFrameChange) const noexcept {
    if (!captured_ || !IsWindow(hwnd_)) return;
    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);
    const HMONITOR monitor = MonitorFromWindow(hwnd_, MONITOR_DEFAULTTONEAREST);
    if (!GetMonitorInfoW(monitor, &mi)) return;
    RECT current{};
    if (!GetWindowRect(hwnd_, &current)) return;
    const bool rectMatches = EqualRect(&current, &mi.rcMonitor) != FALSE;
    const bool topmost = (GetWindowLongPtrW(hwnd_, GWL_EXSTYLE) & WS_EX_TOPMOST) != 0;
    const bool visible = IsWindowVisible(hwnd_) != FALSE;
    if (!forceFrameChange && rectMatches && topmost && visible) return;

    UINT flags = SWP_NOACTIVATE;
    if (forceFrameChange) flags |= SWP_FRAMECHANGED;
    if (!visible) flags |= SWP_SHOWWINDOW;
    SetWindowPos(hwnd_, HWND_TOPMOST, mi.rcMonitor.left, mi.rcMonitor.top,
        mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top,
        flags);
}

void UiState::Restore() noexcept {
    if (!captured_) return;
    if (IsWindow(hwnd_)) {
        SetWindowPos(hwnd_, HWND_NOTOPMOST, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        SetWindowLongPtrW(hwnd_, GWL_STYLE, style_);
        SetWindowLongPtrW(hwnd_, GWL_EXSTYLE, exStyle_);
        SendMessageW(hwnd_, NPPM_HIDETABBAR, 0, tabsHidden_ ? TRUE : FALSE);
        SendMessageW(hwnd_, NPPM_HIDETOOLBAR, 0, toolbarHidden_ ? TRUE : FALSE);
        SendMessageW(hwnd_, NPPM_HIDEMENU, 0, menuHidden_ ? TRUE : FALSE);
        SendMessageW(hwnd_, NPPM_HIDESTATUSBAR, 0, statusHidden_ ? TRUE : FALSE);
        SetWindowPlacement(hwnd_, &placement_);
        if (placement_.showCmd == SW_SHOWNORMAL) {
            SetWindowPos(hwnd_, nullptr, rect_.left, rect_.top, rect_.right - rect_.left,
                         rect_.bottom - rect_.top, SWP_NOZORDER | SWP_FRAMECHANGED);
        } else {
            SetWindowPos(hwnd_, nullptr, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
        }
        DrawMenuBar(hwnd_);
    }
    captured_ = false;
    hwnd_ = nullptr;
}
