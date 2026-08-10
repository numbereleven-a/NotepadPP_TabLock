# Changelog

All notable changes to this project will be documented in this file.

## 1.0 - 2026-08-10

- Lock the active Notepad++ document by Buffer ID without requiring it to be saved first.
- Hide the main Notepad++ UI and keep its window fullscreen and topmost while locked.
- Preserve normal text entry, navigation, selection, undo, redo, optional clipboard commands, and safe saving.
- Block common application-switching shortcuts, unsafe Notepad++ commands, window closing, external clicks, and drag-and-drop.
- Restore the locked buffer after unexpected activation of another document.
- Add configurable Escape hold-to-unlock, autosave, clipboard policy, and debug logging.
- Run keyboard and mouse low-level hooks on dedicated message-loop threads.
- Add paired key-event tracking, explicit modifier state, CFG, version metadata, and policy tests.
- Add English and Russian documentation, a Windows GitHub Actions workflow, and GPL-3.0 licensing.
- Package the x64 release with only `TabLock.dll` at the archive root.
