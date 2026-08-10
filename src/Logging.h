#pragma once
#include <windows.h>
#include <string_view>

class Logging {
public:
    static void Configure(bool enabled) noexcept;
    static void Event(std::wstring_view message) noexcept;
    static void Event(std::wstring_view message, UINT_PTR value) noexcept;
private:
    static bool enabled_;
};
