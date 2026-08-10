#pragma once
#include "Config.h"
#include "GuardWindow.h"
#include "KeyboardGuard.h"
#include "MouseFocusGuard.h"
#include "NppCommandGuard.h"
#include "UiState.h"
#include "../include/PluginInterface.h"
#include <string>

class LockModeController {
public:
    void Initialize(const NppData& data) noexcept;
    bool Enable();
    void Disable() noexcept;
    void Toggle() noexcept;
    void OnNotification(const SCNotification& notification) noexcept;
    void OnWindowMessage(UINT message, WPARAM wParam, LPARAM lParam) noexcept;
    bool IsEnabled() const noexcept { return enabled_; }
    void SetMenuCommandId(int id) noexcept { menuCommandId_ = id; }
private:
    static void GuardWindowCallback(void* context, UINT message, WPARAM wParam,
                                    LPARAM lParam) noexcept;
    bool WarnAboutOtherInstances() const;
    void ActivateLockedBuffer() noexcept;
    void RestoreFocus() noexcept;
    void AutoSave() noexcept;
    std::wstring PathForBuffer(UINT_PTR buffer) const;
    HWND CurrentEditor() const noexcept;

    NppData npp_{};
    Config config_{};
    GuardWindow guardWindow_{};
    UiState ui_{};
    KeyboardGuard keyboard_{};
    MouseFocusGuard mouse_{};
    NppCommandGuard commands_{};
    UINT_PTR lockedBuffer_{};
    int lockedView_{};
    int menuCommandId_{};
    bool enabled_{};
    bool restoringBuffer_{};
    bool lockedHasFile_{};
};
