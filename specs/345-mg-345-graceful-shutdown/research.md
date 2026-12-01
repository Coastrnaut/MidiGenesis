# Research: MG-345 Graceful shutdown

## R1 Order of steps
- Decision: stop dispatch → store edits → mark tasks → close checkpoint; the close checkpoint is the "closed normally"
  record and is written last and only after success.
- Rationale: section 5 item 4; MG-346 relies on "close checkpoint at the head" meaning a clean close.

## R2 Task marking rule
- Decision: reuse `SessionService::recoverAfterRestart` (MG-357 restart rule, recorded system transitions, idempotent,
  never dispatches).
- Alternatives: a separate "close" move (rejected: duplicates the lifecycle authority; the restart rule already says
  "the app stopped while this task was running").

## R3 Windows session end
- Decision: handle `QGuiApplication::commitDataRequest` with the same non-interactive sequence (no dialogs); normal window
  close stays interactive.
- Rationale: S646 (WM_QUERYENDSESSION): applications should answer at once and not prompt; the system shows blocking
  apps after about five seconds. S647 (QGuiApplication session management): commitDataRequest asks the app to save its
  data; no user interaction is possible inside it; do not exit there.

## R4 Unrelated close and the legacy journal
- Decision: a legacy window clears the shared recovery journal only if it wrote it in this run; a read-only workspace
  window writes nothing.
- Rationale: the legacy journal path is per user (AppLocalData), so a second window's close could otherwise erase the
  first window's recovery data.
