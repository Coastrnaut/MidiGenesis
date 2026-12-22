# Contract: lock warning on tempo, metre or key changes (MG-2213)

Core (`midigenesis/orchestration/lock_check.h`, mg_core):
- `LockWarning tempoKeyLockWarning(const Composition& before, const Composition& after)`.
- Item line: `- <kind> "<name>" (bars A-B[, reason "<reason>"]): its <tempo|metre|key, joined "and"> would change from bar N`.
- Head line: `This change reaches locked material:`. Empty items give empty text.
- Unreadable stored region locks add the line `- stored region locks (unreadable): they may be affected`.

Studio (mg_gui):
- `void StudioDocument::setLockWarningConfirm(LockWarningConfirm f)`; empty function = never ask (default).
- `apply()` calls it after the operation succeeded and before committing, only when the warning is non-empty.
- false: returns false, error code `doc.lock_warning.cancelled`, message "Cancelled: the change would reach locked material; nothing changed."
- Main window box: title "Locked material affected", buttons "Change &anyway" (accessible name "Change anyway") and
  "Cancel" (default and escape button), object name `lockWarningBox`.
