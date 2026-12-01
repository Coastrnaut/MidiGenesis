# Implementation Plan: MG-537 Accessible alerts

**Branch**: worktree branch (spec dir `537-mg-537-accessible-alerts`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Coordination**: new files `src/gui/accessible_alerts.{h,cpp}`; a few lines in `mainwindow.{h,cpp}` to create the
centre and connect it to the document and the composer session service. The composer session and document files are
read through their public API only.

## Summary

1. **`AlertCenter : QObject`** (GUI):
   - `enum class AlertKind { Save, Provider, Approval }`, `enum class AlertLevel { Polite, Assertive }`,
     `struct Alert { kind, level, text, time }`, history of the last 20 (`kAlertHistory`, static_assert).
   - `AlertCenter(QWidget* source, std::function<void(QString)> showStatus)`: `source` is the object announcements
     are raised on (the status bar); `showStatus` writes the visible status text.
   - `post(kind, level, text)`: suppresses an identical repeat of the last alert of that kind; appends to history;
     calls `showStatus`; when `QAccessible::isActive()` raises `QAccessibleAnnouncementEvent` with the politeness
     (Qt >= 6.8), otherwise `NameChanged` on the source after setting its accessible name to the text. Never focus.
   - `onSaveBadge(const ws::SaveBadge&)`: Failed (not previously Failed) → Assertive "<badge text>. Choose Edit >
     Retry save to try again."; Saved after a Failed → Polite "Saved again (version N)."
   - `onComposerStatus(const QString& status, int awaiting)`: status classified by `composerAlertLevel(status)`:
     "Failed:", "Cannot start:", "Offline: provider unavailable", "Offline: network use was not allowed",
     "Offline: provider use needs consent" → Assertive provider alert; then approval count changes → Polite
     "%n change(s) wait for your approval." / "No changes wait for your approval."
2. **MainWindow**: creates the centre (source = status bar, showStatus = `statusBar()->showMessage`), connects
   `StudioDocument::saveStateChanged` and `ComposerSessionService::updated` (counting approvable proposal rows);
   accessor `alertCenter()`.
3. **Docs**: research note `mg-537-accessible-alerts.md`, source S714 (QAccessibleAnnouncementEvent), keyboard.md
   paragraph on alerts.

## Technical Context

C++20, MSVC /W4 /WX, Qt 6 (announcement event behind `QT_VERSION >= 6.8`). Test `test_accessible_alerts`
(RUN_SERIAL: starts studio windows; real SQLite workspace for the save failure via the statement hook used by
MG-342 tests; offline composer session for approvals; no network).

## Constitution Check

II pass (GUI only, no network). III pass (no automatic approvals; alerts only inform). V red phase planned. VI: Qt
events counted; no speech claim.

## Test design

- Save: attach workspace, edit, inject I/O error, `flushAutosave` → exactly 1 Announcement (assertive) with "Save
  failed", status bar text equal, focus unchanged (focusChanged count 0, focus widget same); refresh of the same badge
  → 0 more; clear hook, retry → 1 polite "Saved again".
- Provider: `onComposerStatus("Offline: provider unavailable (x).", 0)` through a session started with provider use
  and no provider → assertive provider alert.
- Approval: offline session from a brief, waitForRun → polite "N change(s) wait"; reject all → "No changes wait".
- Unit: classifier table; repeat suppression; history cap 20.
