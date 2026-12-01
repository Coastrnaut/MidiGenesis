# Research: MG-343 Periodic checkpoint

## R1 Interval and bounds
- Decision: 10 s default (section 5 item 4), configurable 2..60 s, measured from the last attempt.
- Rationale: S642 (Office "Help protect your files in case of a crash") ties the interval to the amount of work that
  can be lost and notes that a longer interval trades safety for speed; the AutoRecover copy is a backup, not a
  substitute for saving. Our drafts are small text, so seconds rather than minutes are affordable; 2 s floor avoids
  write storms, 60 s ceiling bounds loss.
- Alternatives: per-keystroke writes (rejected: write storm, no benefit over 10 s); minutes like Office (rejected:
  section 5 sets 10 s).

## R2 Clock
- Decision: core takes caller-supplied milliseconds; the studio uses `QElapsedTimer` (S643: monotonic, unaffected by
  system time changes) and a 1 s QTimer (S640) as a wake-up only.
- Alternatives: wall-clock time (rejected: jumps with time changes).

## R3 What the timer may persist
- Decision: draft and session text only; reserved keys `candidate.*`, `proposal.*`, `result.*` refused; versions and AI
  results never go through the timer (MG-342 autosave, MG-339 receipt).
- Rationale: section 5 item 4 "no timer-only persistence for costly AI outcomes".

## R4 Failure reporting
- Decision: sticky scheduler error + dirty kept + `SaveTracker::failed` (pauses paid work); success never calls
  `committed()` (would claim pending edits saved). Read-only refusals do not pause (not a storage failure).
