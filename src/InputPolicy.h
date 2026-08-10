#pragma once
#include <windows.h>
#include <array>
#include <cstddef>

namespace InputPolicy {

struct Modifiers {
    bool ctrl{};
    bool alt{};
    bool shift{};
    bool rightAlt{};
};

constexpr bool ShouldBlockInitial(DWORD vkCode, const Modifiers& modifiers,
                                  bool allowClipboard, bool allowSave) noexcept {
    if (modifiers.ctrl && modifiers.alt && vkCode == VK_DELETE) return false;
    if (vkCode == VK_LWIN || vkCode == VK_RWIN) return true;
    if (vkCode >= VK_F1 && vkCode <= VK_F24) return true;
    if (modifiers.rightAlt) return false;
    if (modifiers.alt && (vkCode == VK_TAB || vkCode == VK_F4 || vkCode == VK_ESCAPE)) return true;
    if (modifiers.ctrl && vkCode == VK_ESCAPE) return true;
    if (modifiers.ctrl && vkCode != VK_CONTROL && vkCode != VK_LCONTROL && vkCode != VK_RCONTROL) {
        const bool editKey = vkCode == 'A' || vkCode == 'Z' || vkCode == 'Y' ||
            (allowSave && vkCode == 'S') || (allowClipboard &&
            (vkCode == 'C' || vkCode == 'X' || vkCode == 'V'));
        const bool selectionKey = modifiers.shift && (vkCode == VK_LEFT || vkCode == VK_RIGHT ||
            vkCode == VK_UP || vkCode == VK_DOWN || vkCode == VK_HOME || vkCode == VK_END ||
            vkCode == VK_PRIOR || vkCode == VK_NEXT);
        if (!editKey && !selectionKey) return true;
    }
    if (modifiers.alt && vkCode != VK_MENU && vkCode != VK_LMENU && vkCode != VK_RMENU) return true;
    return false;
}

class KeyPairTracker {
public:
    bool Begin(DWORD vkCode, bool block) noexcept {
        const size_t index = static_cast<size_t>(vkCode & 0xFFU);
        if (!down_[index]) {
            down_[index] = true;
            blocked_[index] = block;
        }
        return blocked_[index];
    }

    bool End(DWORD vkCode) noexcept {
        const size_t index = static_cast<size_t>(vkCode & 0xFFU);
        const bool block = down_[index] && blocked_[index];
        down_[index] = false;
        blocked_[index] = false;
        return block;
    }

    void Reset() noexcept {
        down_.fill(false);
        blocked_.fill(false);
    }
private:
    std::array<bool, 256> down_{};
    std::array<bool, 256> blocked_{};
};

}
