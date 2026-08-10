#include "NppCommandGuard.h"
#include "../include/menuCmdID.h"
#include "../include/Scintilla.h"
#include <commctrl.h>

constexpr UINT_PTR kNppSubclass = 0x4B5701;
constexpr UINT_PTR kEditorSubclass = 0x4B5702;

bool NppCommandGuard::Install(HWND npp, HWND main, HWND second,
                              bool allowClipboard, bool allowSave) noexcept {
    npp_ = npp; main_ = main; second_ = second;
    allowClipboard_ = allowClipboard; allowSave_ = allowSave;
    mainDragDropEnabled_ = SendMessageW(main_, SCI_GETDRAGDROPENABLED, 0, 0) != 0;
    secondDragDropEnabled_ = SendMessageW(second_, SCI_GETDRAGDROPENABLED, 0, 0) != 0;
    SendMessageW(main_, SCI_SETDRAGDROPENABLED, FALSE, 0);
    SendMessageW(second_, SCI_SETDRAGDROPENABLED, FALSE, 0);
    if (!SetWindowSubclass(npp_, NppProc, kNppSubclass, reinterpret_cast<DWORD_PTR>(this))) {
        Remove();
        return false;
    }
    if (!SetWindowSubclass(main_, EditorProc, kEditorSubclass, 0)) { Remove(); return false; }
    if (!SetWindowSubclass(second_, EditorProc, kEditorSubclass, 0)) { Remove(); return false; }
    return true;
}
void NppCommandGuard::Remove() noexcept {
    if (IsWindow(main_)) SendMessageW(main_, SCI_SETDRAGDROPENABLED, mainDragDropEnabled_, 0);
    if (IsWindow(second_)) SendMessageW(second_, SCI_SETDRAGDROPENABLED, secondDragDropEnabled_, 0);
    if (IsWindow(npp_)) RemoveWindowSubclass(npp_, NppProc, kNppSubclass);
    if (IsWindow(main_)) RemoveWindowSubclass(main_, EditorProc, kEditorSubclass);
    if (IsWindow(second_)) RemoveWindowSubclass(second_, EditorProc, kEditorSubclass);
    npp_ = main_ = second_ = nullptr;
}
bool NppCommandGuard::IsAllowedCommand(UINT id, bool allowClipboard, bool allowSave) noexcept {
    if ((allowSave && id == IDM_FILE_SAVE) || id == IDM_EDIT_UNDO || id == IDM_EDIT_REDO ||
        id == IDM_EDIT_DELETE || id == IDM_EDIT_SELECTALL) return true;
    return allowClipboard && (id == IDM_EDIT_CUT || id == IDM_EDIT_COPY || id == IDM_EDIT_PASTE);
}
LRESULT CALLBACK NppCommandGuard::NppProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
                                         UINT_PTR, DWORD_PTR data) noexcept {
    auto* self = reinterpret_cast<NppCommandGuard*>(data);
    switch (msg) {
    case WM_COMMAND:
        if (lp == 0 && !IsAllowedCommand(LOWORD(wp), self->allowClipboard_, self->allowSave_)) return 0;
        break;
    case WM_SYSCOMMAND: {
        const UINT command = static_cast<UINT>(wp & 0xFFF0U);
        if (command == SC_SCREENSAVE || command == SC_MONITORPOWER) break;
        return 0;
    }
    case WM_CLOSE:
    case WM_DROPFILES:
    case WM_COPYDATA:
        return 0;
    case WM_NCDESTROY:
        RemoveWindowSubclass(hwnd, NppProc, kNppSubclass);
        break;
    default:
        break;
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}
LRESULT CALLBACK NppCommandGuard::EditorProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
                                            UINT_PTR, DWORD_PTR) noexcept {
    if (msg == WM_CONTEXTMENU || msg == WM_DROPFILES) return 0;
    if (msg == WM_NCDESTROY) RemoveWindowSubclass(hwnd, EditorProc, kEditorSubclass);
    return DefSubclassProc(hwnd, msg, wp, lp);
}
