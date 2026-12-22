# Implementation Plan: MG-2559 Editing context after a setup retry

**Branch**: `feat/spec-ahead-6` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

All in the GUI layer (src/gui), studio window slot.

**ConnectionStatusIndicator** (src/gui/connection_status_indicator.h/.cpp):

1. Remember where the person came from: connect `QApplication::focusChanged(old, now)` in the constructor; when `now == retry_` and `old` is a widget outside this indicator and outside the window's status bar, store `QPointer<QWidget> returnTo_ = old`.
2. `retry()` (lines 72-76) records `retryHadFocus_ = retry_->hasFocus()` before `apply(t)` and clears it when the transition did not change anything (no retry was available; src/ai/provider/connection_status.cpp:248-256). In `apply` (lines 40-57), right after `retry_->setVisible(...)`: if `retryHadFocus_` and Retry is now hidden and `returnTo_` is visible and enabled, call `returnTo_->setFocus(Qt::OtherFocusReason)` (FR-001, FR-003). If `returnTo_` is gone, nothing more is done here (the window's own rule applies, Edge Cases).
3. When the check ends (the next `apply` whose state is no longer Connecting, i.e. from `onConnected` or `onFailure`), or at once when `retryRequested` had no check to run (see 5): if `returnTo_` still has focus (`QApplication::focusWidget() == returnTo_`), emit a new signal `returnedToEditing(QWidget* editor)`; then clear `returnTo_` and `retryHadFocus_`.

**AiConnectionWiring** (src/gui/ai_connection_wiring.cpp):

4. Connect `returnedToEditing` to a slot that builds the context text: if the editor is (or is inside) `window_->studioShell()->layeredRoll()` (studio_shell.h:188), use `roll->modeText()` (pianoroll_raster.h:122); otherwise the editor's `accessibleName()` (falling back to its window title text when empty). It shows `tr("Back to editing: %1").arg(context)` with `window_->statusBar()->showMessage(text, 10000)` only when the status bar shows no newer message (`currentMessage().isEmpty()` or the indicator's own last outcome text), and always posts it with `alertCenter()->post(AlertKind::Provider, AlertLevel::Polite, text)` (FR-002, Edge Cases busy status line).
5. `runCheck` (lines 120-136): when it returns early because no checker exists (Claude, line 125), call `indicator_->checkSkipped()` (new public slot) so the indicator emits `returnedToEditing` at once (Clarifications Q2).

Nothing changes in which provider is checked, what is sent, consent or switching (FR-005). No song, revision, cursor or selection is touched; `setFocus` on the roll keeps its cursor (FR-004).

## Edit path and song kinds

None: no roll edit, no `StudioDocument::apply`, no workspace commit; the same for classic `.mgproj` songs and song workspaces. No lock applies.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets
**Testing**: new slot `returnsToTheRollAfterRetry` in tests/gui/test_ai_connection_wiring.cpp, registered as backlog.r8_286.ac01; regressions test_ai_connection_wiring, test_connection_timeout_status
**Constraints**: offscreen; scripted local checker (no network); no provider contact
**Scale/Scope**: about 2 h

## Constitution Check

- No provider contact in tests; mocks never counted as real; no silent switch, no resend, consent unchanged: PASS
- Keyboard and screen-reader access (focus return, polite announcement, text not colour): PASS
- Qt-free core untouched: PASS
Re-check after design: PASS.

## Project Structure

```text
src/gui/connection_status_indicator.h/.cpp
src/gui/ai_connection_wiring.h/.cpp
tests/gui/test_ai_connection_wiring.cpp
tests/qt/CMakeLists.txt
```

## Complexity Tracking

None.
