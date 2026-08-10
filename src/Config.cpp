#include "Config.h"
#include "../include/Notepad_plus_msgs.h"
#include <algorithm>
#include <cwctype>
#include <iterator>
#include <vector>

namespace {
DWORD readBounded(const wchar_t* section, const wchar_t* key, DWORD fallback,
                  DWORD low, DWORD high, const std::wstring& path) {
    const UINT value = GetPrivateProfileIntW(section, key, fallback, path.c_str());
    return std::clamp<DWORD>(value, low, high);
}
bool readBool(const wchar_t* section, const wchar_t* key, bool fallback, const std::wstring& path) {
    wchar_t value[16]{};
    GetPrivateProfileStringW(section, key, fallback ? L"true" : L"false", value,
                             static_cast<DWORD>(std::size(value)), path.c_str());
    std::wstring text(value);
    std::transform(text.begin(), text.end(), text.begin(), towlower);
    if (text == L"true" || text == L"yes" || text == L"on" || text == L"1") return true;
    if (text == L"false" || text == L"no" || text == L"off" || text == L"0") return false;
    return fallback;
}
}

std::wstring Config::ConfigPath(HWND nppHandle) {
    const auto length = static_cast<size_t>(SendMessageW(nppHandle, NPPM_GETPLUGINSCONFIGDIR, 0, 0));
    if (length == 0 || length > 32767) return {};
    std::vector<wchar_t> buffer(length + 1, L'\0');
    if (!SendMessageW(nppHandle, NPPM_GETPLUGINSCONFIGDIR, buffer.size(),
                      reinterpret_cast<LPARAM>(buffer.data()))) return {};
    return std::wstring(buffer.data()) + L"\\TabLock.ini";
}

Config Config::Load(HWND nppHandle) {
    Config c;
    const auto path = ConfigPath(nppHandle);
    if (path.empty()) return c;
    c.escapeHoldMs = readBounded(L"TabLock", L"EscapeHoldMs", 5000, 1000, 30000, path);
    c.autoSave = readBool(L"TabLock", L"AutoSave", true, path);
    c.autoSaveIntervalMs = readBounded(L"TabLock", L"AutoSaveIntervalMs", 5000, 1000, 600000, path);
    c.allowClipboard = readBool(L"TabLock", L"AllowClipboard", true, path);
    c.debugLog = readBool(L"TabLock", L"DebugLog", false, path);
    return c;
}
