# Research: whole song re-check after a local repair

## What exists

- Decision: no product change.
- Rationale: `src/orchestration/autonomy/autonomy_loop.cpp` builds the candidate, calls `evaluateLoopSong` on the whole
  candidate, then compares every check that held before. Run by hand on 2026-12-21 with an authored repair that lifts BASS
  in bars 5 to 8 while repairing KEYS in bars 1 to 4: refused, `located.01` named.
- Alternatives considered: a new "scope" field in the log. Rejected: the check step already lists every check, and a new
  field would change the hash chain of every recorded run.

## Why the existing tests are not enough

- `core.r6_auto_loop_recheck` plants its breaks inside the library and in the repaired bars or the tempo; it does not read
  the log and has no planted "only the repaired span".
- `cli.auto_regressions_refused` reads a counter, not the checks.

## Case design

- Decision: two located limits, KEYS bars 1 to 4 (fails at first) and BASS bars 5 to 8 (holds at first).
- Rationale: a span-only re-check of KEYS bars 1 to 4 would accept the first case; only a whole-song one refuses it.
