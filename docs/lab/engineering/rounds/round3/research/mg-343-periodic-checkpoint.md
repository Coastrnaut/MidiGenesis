# MG-343 Periodic checkpoint: research notes

Round 3 research note (one file per feature). New sources S642 and S643 are registered in docs/lab/engineering/research/sources.json
and docs/lab/engineering/research/source-register.md (read live on 2026-11-30, read-only page fetches). Reused: S640 (QTimer). Claims
are paraphrased. Nothing was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S642 | Help protect your files in case of a crash (Microsoft 365) | AutoRecover interval; Tip; Important | A shorter AutoRecover interval limits lost work, a longer one may be slightly faster; AutoRecover is not a substitute for saving. | Periodic recovery copies bound draft loss to one interval while real saves stay event-driven. | Minute-scale intervals; per-keystroke writes. | `core.workspace_checkpoint_standalone` checkTimer |
| S643 | QElapsedTimer Class (Qt 6) | Reference Clocks; isMonotonic | Monotonic reference clock, unaffected by system time changes; values are process-local. | Deadlines on a monotonic clock; only UTC times are stored. | Wall-clock deadlines. | `test_studio_checkpoint` |
| S640 (reused) | QTimer Class (Qt 6) | Accuracy and Timer Resolution | Coarse timers may wake early or late. | A 1 s wake-up; the scheduler decides due-ness. | Timer interval = checkpoint interval. | `test_studio_checkpoint` |

## Design summary

`mg::ws::CheckpointScheduler` (Qt-free) keeps the branch's draft bundle (MG-328) as an overlay. Changing a draft marks it
dirty and writes nothing; while dirty, one checkpoint (reason timer) is written once the interval (default 10 s,
2..60 s) has passed since the last attempt. Stage transitions (including the start of a studio session and the
composer session's persist points), explicit Save draft (manual) and close write at once. Reserved AI-outcome keys
(candidate.*, proposal.*, result.*) are refused: costly results are made durable at receipt (MG-339), never by a timer.
Checkpoints never create versions; the MG-342 autosave stores manual edits on its own event-driven schedule. A failed
checkpoint keeps the data dirty, is sticky in the scheduler view and marks critical persistence unavailable (paid work
pauses); the next success clears only the failure the scheduler itself reported and never marks edits saved.

## Observed result (this host, 2026-11-30)

Core check with simulated milliseconds: a clean scheduler wrote 0 checkpoints over 120 s; a dirty draft was written at
exactly 10 s and not before; 60 s of typing every 100 ms gave 6 checkpoints; stage, close and manual reasons were stored
at once; an injected commit failure kept the draft dirty with a sticky error and paused paid work until the next
interval's checkpoint succeeded; a read-only store refused without pausing; reserved keys were refused; the autosave
stored an edit at 500 ms while 60 s of ticks added no version. Studio test on a real SQLite workspace: see
.autonomy/evidence/MG-343/.

## Limits

Process-level only; no power-cut claim. The studio ticks once a second, so a draft may be kept up to about 1 s after
its interval. No human study of the interval.
