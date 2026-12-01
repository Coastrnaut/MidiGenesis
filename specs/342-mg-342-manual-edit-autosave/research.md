# Research: MG-342 Manual edit autosave

## R1 Debounce versus per-gesture commit
- Decision: debounce 500 ms after the last completed edit, capped at 2000 ms after the first pending edit; 0 = commit
  at once (MG-327 behaviour, kept as the programmatic default).
- Rationale: autocreator.md section 5 item 4 sets ~500 ms; bursts (arrow-key nudges, spin boxes) would otherwise create
  one version per step. The cap bounds the window of unsaved work during continuous editing. S463 (response-time
  limits): about 1 s keeps the flow of thought, so saving must never block input; a 2 s cap keeps exposure short.
- Alternatives: commit per gesture only (rejected: version flood for repeated key edits); fixed interval timer
  (rejected: timer-only persistence delays single edits).

## R2 Timer source
- Decision: core uses caller-supplied millisecond time (simulated in tests); the studio uses a single-shot QTimer
  re-armed at each deadline (S640: `start()` on a running timer restarts it; coarse timers may fire up to 5% of the
  interval early, so the scheduler re-checks the deadline and re-arms instead of trusting the wake-up).
- Alternatives: a thread with sleep (rejected: needless thread; the store is GUI-thread owned in attached mode).

## R3 Status indication
- Decision: badge states clean / pending / saving / saved (with version) / failed (with reason + Retry). S641 (Office
  AutoSave) saves "every few seconds" but its page describes no saved/saving indicator, so it gives no pattern to copy;
  we show the state explicitly and name the stored version.
- Alternatives: dirty asterisk only (rejected: does not distinguish pending vs failed vs saved).

## R4 Refusal vs failure
- Decision: refusals (ws.service.stale|locked|read_only|not_permitted|text|noop, ws.envelope.*, ws.bridge.*) discard the
  pending copy and return to the stored head; persistence errors (ws.store.*, ws.blob.*, anything else) keep it and are
  sticky failures that pause paid work (MG-337 FR-007).
- Rationale: a refused edit can never succeed by retrying; a storage failure may.
