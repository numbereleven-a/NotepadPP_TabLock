#include "LockModeController.h"
#include "Logging.h"
#include "Messages.h"
#include "../include/Notepad_plus_msgs.h"
#include "../include/Scintilla.h"
#include <TlHelp32.h>
#include <algorithm>
#include <cwchar>
#include <iterator>
#include <vector>

void LockModeController::Initialize(const NppData& data) noexcept { npp_ = data; }

void LockModeController::GuardWindowCallback(void* context, UINT message, WPARAM wParam,
                                             LPARAM lParam) noexcept {
    static_cast<LockModeController*>(context)->OnWindowMessage(message, wParam, lParam);
}

std::wstring LockModeController::PathForBuffer(UINT_PTR buffer) const {
    const LRESULT length = SendMessageW(npp_._nppHandle, NPPM_GETFULLPATHFROMBUFFERID, buffer, 0);
    if (length <= 0 || length > 32767) return {};
    std::vector<wchar_t> path(static_cast<size_t>(length) + 1, L'\0');
    if (SendMessageW(npp_._nppHandle, NPPM_GETFULLPATHFROMBUFFERID, buffer,
                     reinterpret_cast<LPARAM>(path.data())) < 0) return {};
    return path.data();
}

bool LockModeController::WarnAboutOtherInstances() const {
    wchar_t currentPath[32768]{};
    DWORD currentPathLength = static_cast<DWORD>(std::size(currentPath));
    if (!QueryFullProcessImageNameW(GetCurrentProcess(), 0, currentPath, &currentPathLength)) {
        return MessageBoxW(npp_._nppHandle,
            L"TabLock could not verify whether another copy of this Notepad++ executable is running. Continue anyway?",
            L"TabLock warning", MB_ICONWARNING | MB_YESNO | MB_DEFBUTTON2) == IDYES;
    }
    const wchar_t* currentName = wcsrchr(currentPath, L'\\');
    currentName = currentName ? currentName + 1 : currentPath;
    HANDLE raw = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (raw == INVALID_HANDLE_VALUE) {
        return MessageBoxW(npp_._nppHandle,
            L"TabLock could not enumerate running processes. Continue without the other-instance check?",
            L"TabLock warning", MB_ICONWARNING | MB_YESNO | MB_DEFBUTTON2) == IDYES;
    }
    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    bool found = false;
    bool uncertain = false;
    if (Process32FirstW(raw, &entry)) {
        do {
            if (entry.th32ProcessID != GetCurrentProcessId() && _wcsicmp(entry.szExeFile, currentName) == 0) {
                HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, entry.th32ProcessID);
                if (!process) {
                    uncertain = true;
                    continue;
                }
                wchar_t candidatePath[32768]{};
                DWORD candidateLength = static_cast<DWORD>(std::size(candidatePath));
                if (QueryFullProcessImageNameW(process, 0, candidatePath, &candidateLength)) {
                    found = _wcsicmp(candidatePath, currentPath) == 0;
                } else {
                    uncertain = true;
                }
                CloseHandle(process);
                if (found) break;
            }
        } while (Process32NextW(raw, &entry));
    } else {
        uncertain = true;
    }
    CloseHandle(raw);
    if (found) {
        return MessageBoxW(npp_._nppHandle,
            L"Another process from the same Notepad++ executable is running. TabLock cannot control it. Continue anyway?",
            L"TabLock warning", MB_ICONWARNING | MB_YESNO | MB_DEFBUTTON2) == IDYES;
    }
    if (uncertain) {
        return MessageBoxW(npp_._nppHandle,
            L"TabLock could not inspect every process with the same executable name. Continue anyway?",
            L"TabLock warning", MB_ICONWARNING | MB_YESNO | MB_DEFBUTTON2) == IDYES;
    }
    return true;
}

bool LockModeController::Enable() {
    if (enabled_ || !IsWindow(npp_._nppHandle)) return enabled_;
    config_ = Config::Load(npp_._nppHandle);
    Logging::Configure(config_.debugLog);
    lockedBuffer_ = static_cast<UINT_PTR>(SendMessageW(npp_._nppHandle, NPPM_GETCURRENTBUFFERID, 0, 0));
    lockedView_ = static_cast<int>(SendMessageW(npp_._nppHandle, NPPM_GETCURRENTVIEW, 0, 0));
    if (!lockedBuffer_ || !WarnAboutOtherInstances()) {
        lockedBuffer_ = 0;
        return false;
    }
    const std::wstring lockedPath = PathForBuffer(lockedBuffer_);
    const DWORD attributes = lockedPath.empty() ? INVALID_FILE_ATTRIBUTES : GetFileAttributesW(lockedPath.c_str());
    lockedHasFile_ = attributes != INVALID_FILE_ATTRIBUTES &&
                     (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
    if (!guardWindow_.Create(GuardWindowCallback, this)) {
        lockedBuffer_ = 0;
        MessageBoxW(npp_._nppHandle, L"TabLock could not create its guard window.",
                    L"TabLock", MB_ICONERROR | MB_OK);
        return false;
    }
    if (!ui_.CaptureAndApply(npp_._nppHandle)) {
        guardWindow_.Destroy();
        lockedBuffer_ = 0;
        return false;
    }
    if (!commands_.Install(npp_._nppHandle, npp_._scintillaMainHandle,
                           npp_._scintillaSecondHandle, config_.allowClipboard, lockedHasFile_) ||
        !keyboard_.Install(guardWindow_.Handle(), config_.escapeHoldMs, config_.allowClipboard,
                           lockedHasFile_) ||
        !mouse_.Install(npp_._nppHandle)) {
        Logging::Event(L"hook error");
        commands_.Remove(); keyboard_.Remove(); mouse_.Remove(); ui_.Restore(); guardWindow_.Destroy();
        MessageBoxW(npp_._nppHandle, L"TabLock could not install its user-mode guards.",
                    L"TabLock", MB_ICONERROR | MB_OK);
        lockedBuffer_ = 0;
        return false;
    }
    enabled_ = true;
    const bool guardTimerOk = SetTimer(guardWindow_.Handle(), TABLOCK_TIMER_GUARD, 250, nullptr) != 0;
    const bool autoSaveTimerOk = !config_.autoSave ||
        SetTimer(guardWindow_.Handle(), TABLOCK_TIMER_AUTOSAVE, config_.autoSaveIntervalMs, nullptr) != 0;
    if (!guardTimerOk || !autoSaveTimerOk) {
        Logging::Event(L"timer error");
        Disable();
        MessageBoxW(npp_._nppHandle, L"TabLock could not start its guard timers.",
                    L"TabLock", MB_ICONERROR | MB_OK);
        return false;
    }
    SendMessageW(npp_._nppHandle, NPPM_SETMENUITEMCHECK, menuCommandId_, TRUE);
    SetFocus(CurrentEditor());
    Logging::Event(L"mode enabled");
    Logging::Event(L"target buffer", lockedBuffer_);
    return true;
}

void LockModeController::Disable() noexcept {
    if (!enabled_ && !ui_.IsCaptured()) return;
    enabled_ = false;
    if (guardWindow_.Handle()) {
        KillTimer(guardWindow_.Handle(), TABLOCK_TIMER_GUARD);
        KillTimer(guardWindow_.Handle(), TABLOCK_TIMER_AUTOSAVE);
    }
    keyboard_.Remove();
    mouse_.Remove();
    commands_.Remove();
    ui_.Restore();
    guardWindow_.Destroy();
    if (IsWindow(npp_._nppHandle)) {
        SendMessageW(npp_._nppHandle, NPPM_SETMENUITEMCHECK, menuCommandId_, FALSE);
    }
    Logging::Event(L"mode disabled");
    lockedBuffer_ = 0;
    lockedHasFile_ = false;
}

void LockModeController::Toggle() noexcept {
    try { if (enabled_) Disable(); else Enable(); }
    catch (...) { Disable(); }
}

HWND LockModeController::CurrentEditor() const noexcept {
    return lockedView_ == 0 ? npp_._scintillaMainHandle : npp_._scintillaSecondHandle;
}

void LockModeController::ActivateLockedBuffer() noexcept {
    if (!enabled_ || restoringBuffer_) return;
    const UINT_PTR current = static_cast<UINT_PTR>(SendMessageW(npp_._nppHandle, NPPM_GETCURRENTBUFFERID, 0, 0));
    if (current == lockedBuffer_) {
        lockedView_ = static_cast<int>(SendMessageW(npp_._nppHandle, NPPM_GETCURRENTVIEW, 0, 0));
        return;
    }
    const LRESULT encoded = SendMessageW(npp_._nppHandle, NPPM_GETPOSFROMBUFFERID, lockedBuffer_, lockedView_);
    if (encoded < 0) { Disable(); return; }
    const auto raw = static_cast<unsigned int>(encoded);
    const int view = static_cast<int>(raw >> 30);
    const int index = static_cast<int>(raw & 0x3FFFFFFFU);
    restoringBuffer_ = true;
    lockedView_ = view;
    SendMessageW(npp_._nppHandle, NPPM_ACTIVATEDOC, view, index);
    restoringBuffer_ = false;
    SetFocus(view == 0 ? npp_._scintillaMainHandle : npp_._scintillaSecondHandle);
    Logging::Event(L"locked buffer restored");
}

void LockModeController::RestoreFocus() noexcept {
    if (!enabled_) return;
    ui_.KeepFullscreenTopmost();
    ActivateLockedBuffer();
    if (!enabled_) return;
    const HWND foreground = GetForegroundWindow();
    if (foreground != npp_._nppHandle && GetAncestor(foreground, GA_ROOTOWNER) != npp_._nppHandle) {
        ShowWindow(npp_._nppHandle, SW_RESTORE);
        SetForegroundWindow(npp_._nppHandle);
        Logging::Event(L"focus restored");
    }
    SetFocus(CurrentEditor());
}

void LockModeController::AutoSave() noexcept {
    if (!enabled_ || !config_.autoSave || !lockedHasFile_) return;
    if (static_cast<UINT_PTR>(SendMessageW(npp_._nppHandle, NPPM_GETCURRENTBUFFERID, 0, 0)) != lockedBuffer_) return;
    const HWND editor = CurrentEditor();
    if (!IsWindow(editor) || SendMessageW(editor, SCI_GETMODIFY, 0, 0) == 0) return;
    if (!SendMessageW(npp_._nppHandle, NPPM_SAVECURRENTFILE, 0, 0)) {
        MessageBeep(MB_ICONWARNING);
        Logging::Event(L"autosave failed");
    }
}

void LockModeController::OnNotification(const SCNotification& n) noexcept {
    if (n.nmhdr.hwndFrom != npp_._nppHandle) return;
    if (n.nmhdr.code == NPPN_SHUTDOWN) { Disable(); return; }
    if (enabled_ && n.nmhdr.code == NPPN_BUFFERACTIVATED) ActivateLockedBuffer();
}

void LockModeController::OnWindowMessage(UINT message, WPARAM wParam, LPARAM) noexcept {
    if (!enabled_) return;
    if (message == TABLOCK_WM_UNLOCK) Disable();
    else if (message == WM_TIMER && wParam == TABLOCK_TIMER_GUARD) {
        RestoreFocus();
    } else if (message == WM_TIMER && wParam == TABLOCK_TIMER_AUTOSAVE) AutoSave();
}
