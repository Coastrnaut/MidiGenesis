# Research notes: MG-545 Interaction latency

Sources: S756 (Nielsen, response time limits), S757 (Qt QCoreApplication::sendEvent); S754, S755 reused.
Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S756 Nielsen 1993 | ~0.1 s feels instantaneous (direct manipulation), ~1 s keeps the flow, ~10 s holds attention | Click select, drag preview and visible commit within 100 ms feel direct; durable storage may lag if its state is shown | 50 ms input handling (S754); 1 s for commit | `perf.interaction_latency_checker` |
| S757 Qt sendEvent | Synchronous delivery through notify() to the handler; returns when the handler ran | Real mouse events through the real handler path, ended by the roll's own paint, measure the application's work | OS input injection (SendInput); postEvent + event loop | `perf.interaction_latency_smoke`, effect checks |

## Measured on this host (`.autonomy/evidence/MG-545/latency.json`, `latency.log`)

Host: Intel Core i9-14900K, 32 threads, Windows 11, Qt 6.11.1, Release, windows platform plugin, CPU load 0.21 before /
0.18 after. Songs attached to a temporary durable workspace (schema 7 working tree); roll 1200x600, zoom 1/13, active
track 3. Median of three run p95 (ms); every timed sample passed its effect check (selection, preview, song change,
one new version, undo restore) and produced a paint event.

| Case | click select | drag preview | commit (visible) | 100 ms (click / preview / commit) | durable flush after commit |
|---|---:|---:|---:|---|---:|
| song160 (7k) | 0.48 | 0.82 | 74.5 | met / met / met | 0.000 |
| **notes100k** | **7.29** | **9.05** | **1,223** | **met / met / MISSED** | 0.001 |
| notes1m (3 drags per run) | 70.9 | 70.0 | 13,877 | met / met / MISSED | 0.001 |

Core hit test (`roll::hitTest`, no event, no paint): p95 below 0.001 ms at every size.

Reading: selection and drag preview answer well inside 100 ms at 100k notes (and still within it at 1M). Ending a
drag does not: at 100k notes the release takes about 1.2 s (p95) before the edited frame is drawn; at 1M about 14 s.
The durable flush afterwards costs nothing because the commit already stored the version synchronously inside the
release handling (the revision sequence had advanced before the flush). This identifies the commit path - storing a
full version of the song on the UI thread when a gesture ends - as the place the 100 ms input target fails for large
songs; where inside it the time goes (serialisation, hashing, storage, scene rebuild) was not profiled here and is
left to the async-jobs and memory-budget features (MG-547, MG-548).

## Effect checks as implemented

- Every timed sample ends after the roll drew the frame through its own paintEvent (`QWidget::render` into an image,
  synchronous on every platform); a paint-event counter on the roll must have advanced, otherwise the sample fails.
  The plan named `QWidget::repaint()`; on the offscreen test platform repaint-ended samples took about 0.02 ms, which
  suggested no paint had happened (not confirmed), so render with the counter is used everywhere.
- Commit: the dragged note's start in the document differs from its start before the press (a whole-song byte compare
  of a 1M-note song per sample was not used); durable flush: the revision sequence is exactly one higher than before
  the press; undo: the note's start is back to its original value.

## Earlier attempts (kept as evidence)

- First native run: the benchmark's own effect checks failed on dense songs - presses on overlapping notes open the
  MG-415 pick list instead of selecting, and an undo after a refused drag undid the seed version. Points are now
  unambiguous body presses (exactly one hit candidate) and undo only follows a successful commit.
- Second run: stopped after about 70 minutes in the notes1m part (20 drags x 3 runs, every commit and undo storing a
  full 1M-note version); notes1m now uses 3 drags per run (`latency-stopped-run.log`).

## Limits

- Excludes OS input queueing and display presentation; real end-to-end latency is larger.
- "Commit (visible)" includes the synchronous durable store of the studio's current gesture path; it is reported as
  measured, not split.
- This host is not a designated reference host (owner-pending).

## Drag-release fix (MG-547 prerequisite, 2026-12-01)

Defect: ending a drag on notes100k took 1.22 s (13.9 s on notes1m) because the release stored a full version
synchronously on the UI thread. Fix:

- With an autosave pause (the studio window's 500 ms) on a writable durable workspace, `StudioDocument` hands the due
  copy to the workspace writer thread (`WriterQueue`, its own SQLite connection); `ws::storeEdit` stores it through
  `DocumentBridge::edit` (the single compare-and-commit path, stale refusal if the head moved) and the UI thread only
  adopts the committed head (`DocumentBridge::adoptHead`, no re-read) and keeps showing the same song object. The badge
  says "Saving..." while the copy is in flight and never "Saved" before the commit (an edit made meanwhile keeps it
  "Unsaved changes"); one version per stored burst; actions that need the stored head (undo, approvals, export,
  token, close) wait for the store in flight first. Pause 0 (the MG-327 contract) still stores at once on the calling
  thread.
- `pianoroll::validateEdit` located a drag's targets by indexing every note of the song (a map of 100,000 entries,
  about 20 ms, twice per release); it now indexes only the named notes (same checks, same results).
- The bench gained schema v2: `--debounce` (default 500, as the studio), `--sync-store`, and the row `store_ui_block`
  (longest single UI-thread event-processing stretch between the release and the stored version, 100 ms target).

Measured on this host (i9-14900K, Release, windows platform; other agents were building, load recorded):

| Case | commit (visible) before | commit after | store_ui_block, stores on UI thread (red) | store_ui_block after |
|---|---:|---:|---:|---:|
| song160 | 74.5 | 1.9 | 246 | 1.0 |
| **notes100k** | **1,223** | **76.4 (met)** | **3,523** | **15.1 (met)** |
| notes1m | 13,877 | 689 (MISSED) | not run | 72.1 (met) |

Median of three run p95 in ms. Before = `latency.json` (MG-545, synchronous store at release, pause 0); red =
`fix-red-phase.json` (pause 500, `--sync-store 1`: the release is fast-ish but the store then blocks the event loop,
load 0.96 before the run; one run of song160 had a 22 s stretch); after = `fix-after.json` (load 0.12 before / 0.86
after). A separate one-run check at lower load measured the notes100k commit at 27 ms; the 76 ms above is the recorded
value. notes1m still misses 100 ms at release (scene rebuild and copy of a 1M-note song on the UI thread, about 0.7 s)
- reported as missed; incremental scene updates are future work.
