#include "LockModeController.h"
#include "Config.h"
#include "Version.h"
#include "../include/PluginInterface.h"
#include "../include/Notepad_plus_msgs.h"
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <cwchar>
#include <string>

namespace {
constexpr wchar_t kPluginName[] = L"TabLock";
constexpr wchar_t kRepositoryUrl[] =
    L"https://github.com/numbereleven-a/NotepadPP_TabLock";
constexpr int kCommandCount = 2;
FuncItem g_commands[kCommandCount]{};
NppData g_npp{};
LockModeController g_controller;

void ToggleEnabled() {
    g_controller.SetMenuCommandId(g_commands[0]._cmdID);
    g_controller.Toggle();
}

HRESULT CALLBACK AboutDialogCallback(HWND, UINT notification, WPARAM, LPARAM parameter,
                                     LONG_PTR) {
    if (notification == TDN_HYPERLINK_CLICKED && parameter != 0) {
        const auto* url = reinterpret_cast<const wchar_t*>(parameter);
        if (wcscmp(url, kRepositoryUrl) == 0) {
            ShellExecuteW(nullptr, L"open", url, nullptr, nullptr, SW_SHOWNORMAL);
        }
    }
    return S_OK;
}

void ShowSettingsAndAbout() {
    const Config config = Config::Load(g_npp._nppHandle);
    std::wstring content =
        L"Keeps the current Notepad++ document available for typing while blocking "
        L"accidental window switching, menu commands and system shortcuts.\n\n"
        L"Current settings:\nEscape hold: " + std::to_wstring(config.escapeHoldMs) + L" ms\n";
    content += L"Autosave: ";
    content += config.autoSave ? L"on" : L"off";
    content += L"\nAutosave interval: " + std::to_wstring(config.autoSaveIntervalMs) + L" ms\n";
    content += L"Clipboard: ";
    content += config.allowClipboard ? L"allowed" : L"blocked";
    content += L"\n\nThis user-mode convenience feature is not a Windows security boundary.\n\n";
    const std::wstring plainContent = content;
    content += L"GitHub: <a href=\"";
    content += kRepositoryUrl;
    content += L"\">";
    content += kRepositoryUrl;
    content += L"</a>";

    TASKDIALOGCONFIG dialog{};
    dialog.cbSize = sizeof(dialog);
    dialog.hwndParent = g_npp._nppHandle;
    dialog.dwFlags = TDF_ENABLE_HYPERLINKS | TDF_ALLOW_DIALOG_CANCELLATION;
    dialog.dwCommonButtons = TDCBF_OK_BUTTON;
    dialog.pszWindowTitle = kPluginName;
    dialog.pszMainInstruction = L"TabLock " TABLOCK_VERSION_WSTRING;
    dialog.pszContent = content.c_str();
    dialog.pszFooter = L"License: GPL-3.0-or-later";
    dialog.pfCallback = AboutDialogCallback;
    if (FAILED(TaskDialogIndirect(&dialog, nullptr, nullptr, nullptr))) {
        std::wstring fallback = L"TabLock " TABLOCK_VERSION_WSTRING L"\n\n";
        fallback += plainContent;
        fallback += L"GitHub: ";
        fallback += kRepositoryUrl;
        fallback += L"\n\nLicense: GPL-3.0-or-later";
        MessageBoxW(g_npp._nppHandle, fallback.c_str(), L"TabLock settings / about",
                    MB_OK | MB_ICONINFORMATION);
    }
}
}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) DisableThreadLibraryCalls(module);
    return TRUE;
}

extern "C" __declspec(dllexport) void setInfo(NppData data) {
    g_npp = data;
    g_controller.Initialize(data);
    wcscpy_s(g_commands[0]._itemName, L"Enabled");
    g_commands[0]._pFunc = ToggleEnabled;
    g_commands[0]._init2Check = false;
    g_commands[0]._pShKey = nullptr;
    wcscpy_s(g_commands[1]._itemName, L"Settings / About...");
    g_commands[1]._pFunc = ShowSettingsAndAbout;
    g_commands[1]._init2Check = false;
    g_commands[1]._pShKey = nullptr;
}

extern "C" __declspec(dllexport) const wchar_t* getName() { return kPluginName; }

extern "C" __declspec(dllexport) FuncItem* getFuncsArray(int* count) {
    if (count) *count = kCommandCount;
    return g_commands;
}

extern "C" __declspec(dllexport) void beNotified(SCNotification* notification) {
    if (!notification) return;
    g_controller.SetMenuCommandId(g_commands[0]._cmdID);
    g_controller.OnNotification(*notification);
}

extern "C" __declspec(dllexport) LRESULT messageProc(UINT, WPARAM, LPARAM) { return TRUE; }
extern "C" __declspec(dllexport) BOOL isUnicode() { return TRUE; }
