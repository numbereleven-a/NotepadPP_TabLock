#include "Logging.h"
#include <cwchar>
#include <iterator>
#include <string>

bool Logging::enabled_ = false;
void Logging::Configure(bool enabled) noexcept {
#ifdef _DEBUG
    enabled_ = enabled;
#else
    (void)enabled;
    enabled_ = false;
#endif
}
void Logging::Event(std::wstring_view message) noexcept {
    if (!enabled_) return;
    std::wstring line = L"[TabLock] ";
    line.append(message);
    line.append(L"\r\n");
    OutputDebugStringW(line.c_str());
}
void Logging::Event(std::wstring_view message, UINT_PTR value) noexcept {
    if (!enabled_) return;
    wchar_t number[32]{};
    _ui64tow_s(static_cast<unsigned long long>(value), number, std::size(number), 10);
    std::wstring line(message);
    line.append(L": ").append(number);
    Event(line);
}
