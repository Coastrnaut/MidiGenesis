# Recorded measurements and walkthrough results of rounds 3 to 5

What the round 3 features measured, on which computer, and with which limits. One section per feature; the text is the
text of the feature's former source note (commit c2a3c917b, folder `../research/`), only heading levels and link paths are changed.
The numbers are records of the named runs, not promises: most runs shared the computer with other work. Source numbers (S...)
are entries of `tools/repo_check/data/research/register/sources.jsonl`. The performance gate's own records are in
[a section of this page](#performance-gate-recorded-runs-mg-551) and [its source note](../../../research/studio-research-notes.md#research-notes-mg-551-performance-gate).

The first part holds eight complete pages, the second part shorter observed results. The third part holds nine more complete
pages: the gates, walkthroughs and runbooks of rounds 3 to 5 (commit da4674fb7, word for word, heading levels and links changed).

## MG-542 Performance baseline

Sources: S750, S751 (new); conventions reused from MG-289 (`profile_tool`) and MG-430 (`roll::summarize`).
Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S750 PROCESS_MEMORY_COUNTERS_EX | Peak working set and peak commit charge (private bytes) are lifetime peaks of a process | One child process per journey makes the peaks attributable to that journey | In-process deltas; heap hooks; ETW | `perf.studio_baseline_smoke`, `perf.studio_baseline_record` |
| S751 GetSystemTimes | Idle, kernel (including idle) and user ticks summed over processors | Busy fraction before/after a run exposes a loaded host | PDH counters; no record | `perf.studio_baseline_checker` |

Design notes (project decisions):

- Six journeys, each in its own child process: paint, edit, save, open, generate, playback (definitions in
  specs/542-mg-542-performance-baseline/plan.md). Every repetition must reproduce the same output hash; a journey
  that does not fails instead of reporting a time.
- Nearest-rank percentiles, the same definition as MG-289 and MG-430.
- The report (`mg.studio.baseline.v1`) carries CPU, logical processors, physical memory, OS and kernel, compiler,
  Qt, build configuration, platform plugin, source revision, UTC time and host load; `mg_repo_check perf-baseline`
  refuses a Debug report as a baseline.

### Recorded baseline

Raw reports and the comparison: `.autonomy/evidence/MG-542/baseline-run1.json`, `baseline-run2.json`,
`comparison.md`. Host: Intel Core i9-14900K, 32 logical processors, 63.7 GiB, Windows 11 (kernel 10.0.26300),
MSVC 19.51, Qt 6.11.1, Release, windows platform plugin, 30 repetitions after 3 warm-ups per journey. Both runs were
taken while other builds used the machine (CPU load 0.96/1.00 and 0.58/0.43 before/after): **loaded host**, not
idle-host numbers.

| Journey | p50 run 1 / run 2 (ms) | p95 run 1 / run 2 (ms) | peak working set (MiB) |
|---|---|---|---|
| paint (roll render, 7,000 notes) | 8.07 / 14.03 | 11.10 / 19.37 | 43 |
| edit (apply + repaint) | 88.9 / 82.1 | 190.7 / 229.4 | 55 |
| save (durable commit) | 6.14 / 4.53 | 15.71 / 5.50 | 39 |
| open (attach workspace) | 107.1 / 64.1 | 642.4 / 72.4 | 37 |
| generate (full preset song) | 12.3 / 11.9 | 18.2 / 13.2 | 29 |
| playback (1 s of audio) | 20.5 / 9.15 | 37.2 / 10.3 | 23 |

The run-to-run spread under load reaches 74% (paint p50) and 9x (open p95); a later comparison should use an idle
host and treat differences of this size as noise. Every repetition of a journey produced the same output hash and the
two runs produced the same hashes.

### Limits

- This host only; no designated reference host exists (owner-pending). The host is shared with concurrent builds;
  the load columns say how busy it was.
- "Paint" is `QWidget::render` into an image (the widget's real paint path), not display latency.
- The playback journey measures rendering one second of audio offline, not audio device latency or glitches.
- The baseline asserts nothing about the AutoCreator section 7 design targets; MG-544/MG-545 compare against them.

## MG-543 Stress fixtures

Sources: S752, S753 (new). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S752 LoC Standard MIDI File description | SMF wraps MIDI sequence data: header chunk, track chunks, meta-events | Writing cases as SMF makes them usable elsewhere; re-import proves counts survive | Generator only; MusicXML; project JSON | `core.stress_fixtures`, `perf.stress_fixture_tool_write` |
| S753 O'Neill, PCG report | Plain LCGs are fast but statistically weak; PCG permutes LCG output | Fixtures need reproducibility, not statistical quality; keep the MG-430 LCG and pin output by fingerprint | PCG, mt19937; stored files | `core.stress_fixtures` (recorded fingerprints) |

### Catalogue

| Case | Seed | Notes | Bars | Per-track (drums, bass, piano, lead, pad, strings, arpeggio) | Fingerprint (first 12) |
|---|---:|---:|---:|---|---|
| song160 | 543001 | 7,000 | 160 | 2,100 / 560 / 1,400 / 700 / 350 / 840 / 1,050 | 88ba3e636330 |
| notes100k | 543100 | 100,000 | 160 | 30,000 / 8,000 / 20,000 / 10,000 / 5,000 / 12,000 / 15,000 | d5a4f255fde9 |
| notes1m | 543999 | 1,000,000 | 160 | 300,000 / 80,000 / 200,000 / 100,000 / 50,000 / 120,000 / 150,000 | 484323dc2241 |

Bounds: 7..2,000,000 notes and 1..1,000 bars, refused before allocation (`stress.notes`, `stress.bars`); note storage
reserved exactly (capacity = count).

### Provenance

Every note comes from a seeded linear congruential sequence and per-track pitch/length ranges written in
`src/pianoroll/stress.cpp`. The generator reads no file, corpus, melody or rhythm table; it does not imitate any
song or artist. The content is random test data, not music offered as composition, and no quality claim is made.

### Measured on this host (`.autonomy/evidence/MG-543/measure.log`, Release, CPU load 0.50 before / 0.73 after)

| Case | Creation p50 / max (5 runs) | Note storage | Process peak working set after the case |
|---|---|---|---|
| song160 | 0.6 / 0.7 ms | 0.5 MiB | 4.9 MiB |
| notes100k | 9.0 / 9.3 ms | 6.9 MiB | 14.4 MiB |
| notes1m | 146.8 / 173.2 ms | 68.7 MiB | 106.1 MiB |

SMF round trip (check, Release): notes100k 800,311 bytes, notes1m 8,000,240 bytes; per-channel counts identical,
no unmatched note-offs or dangling note-ons.

### Limits

- Host: Intel Core i9-14900K, 32 threads, shared with concurrent builds (load recorded). The peak working set is the
  process peak after creating that case (cases run smallest first), not an isolated per-case peak.
- Overlapping same-pitch notes exist in the random content; the SMF reader pairs them without loss here, but other
  tools may pair overlapping notes differently.

## MG-544 Frame budget

Sources: S754 (web.dev RAIL model), S755 (Microsoft Learn, high-resolution time stamps). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S754 RAIL | ~16 ms per frame at 60 fps, of which app work should be ~10 ms; input transitions within 100 ms | A work-only time at 16.7 ms leaves no presentation margin; report work-only time and name presentation as excluded | Measure presented frames (no display probe in a remote session) | `perf.frame_budget_checker` |
| S755 QPC time stamps | QPC (steady_clock on MSVC) gives sub-microsecond interval resolution | Timer resolution is not a limit for ms frames; variance comes from load | GetTickCount64 (10-16 ms resolution) | `perf.frame_budget_smoke` |

### Measured on this host (`.autonomy/evidence/MG-544/frame-budget.json`, `frame-budget.log`)

Host: Intel Core i9-14900K, 32 threads, Windows 11 (kernel 10.0.26300), Qt 6.11.1, Release, windows platform plugin,
remote session; the only OpenGL is Qt's software fallback "Gallium 0.4 on llvmpipe" (flagged `software_gl`), so the
"accelerated" rows are software OpenGL, not GPU acceleration. CPU load 0.11 before, 1.00 after (other builds started
during the run): **loaded host**. View 1200x600, row height 8, active track 3; three runs after a warm-up pass; values
are the median of the three run p95 (ms); 240 frames per run (notes1m: 24, see spec clarification).

| Case | Gesture | Raster p95 | 16.7 / 33 ms | Software-GL p95 | 16.7 / 33 ms |
|---|---|---:|---|---:|---|
| song160 (7k) | scroll | 0.50 | met / met | 1.96 | met / met |
| song160 | zoom | 2.50 | met / met | 16.92 | missed / met |
| song160 | overlay | 0.91 | met / met | 3.81 | met / met |
| **notes100k** | **scroll** | **4.00** | **met / met** | 28.92 | missed / met |
| **notes100k** | **zoom** | **33.82** | **missed / missed** | 524.37 | missed / missed |
| **notes100k** | **overlay** | **7.80** | **met / met** | 32.56 | missed / met |
| notes1m | scroll | 36.41 | missed / missed | 281.81 | missed / missed |
| notes1m | zoom | 456.06 | missed / missed | 3686.57 | missed / missed |
| notes1m | overlay | 257.50 | missed / missed | 872.17 | missed / missed |

Reading: on the default raster path the 100k-note song meets 16.7 ms while scrolling and with a proposal overlay, and
misses both targets while zooming out (the zoom gesture reaches the whole 160-bar song, where every note is visible
and drawn). The software OpenGL path is slower than raster everywhere on this host, as MG-429 found; nothing here
measures a hardware GPU. 1M notes misses every target. Run-to-run p95 spread is in the report (e.g. notes100k zoom
software GL 400-657 ms).

### Zoom in the studio window after MG-3081 (2026-12-21)

`gui.zoom_frame_budget` zooms the notes100k song in the real window (roll 1414x578 with the velocity lane) out to the whole
song and back. Same host, busy with a batch gate. p95 of five runs: 101.25, 100.51, 99.44, 130.01 and 134.72 ms before,
28.36, 32.60, 28.55, 26.34 and 33.98 ms after; the target is 33 ms, so one of the five later runs missed it. The table above
is the older bench of the roll widget alone and stays as it was measured. Details:
`specs/3081-mg-3081-bundled-rr04-0029/research.md`.

### Limits

- Work-only frame time: backing-store flush, compositor and display are excluded (S754: the presented frame needs
  extra time); a met work target does not prove a smooth display.
- This host is not a designated reference host (owner-pending); a hardware-GPU console run is owner-pending.
- A first attempt with 240 frames for notes1m was stopped after 65 minutes without finishing on this loaded host.

## MG-545 Interaction latency

Sources: S756 (Nielsen, response time limits), S757 (Qt QCoreApplication::sendEvent); S754, S755 reused.
Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S756 Nielsen 1993 | ~0.1 s feels instantaneous (direct manipulation), ~1 s keeps the flow, ~10 s holds attention | Click select, drag preview and visible commit within 100 ms feel direct; durable storage may lag if its state is shown | 50 ms input handling (S754); 1 s for commit | `perf.interaction_latency_checker` |
| S757 Qt sendEvent | Synchronous delivery through notify() to the handler; returns when the handler ran | Real mouse events through the real handler path, ended by the roll's own paint, measure the application's work | OS input injection (SendInput); postEvent + event loop | `perf.interaction_latency_smoke`, effect checks |

### Measured on this host (`.autonomy/evidence/MG-545/latency.json`, `latency.log`)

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

### Effect checks as implemented

- Every timed sample ends after the roll drew the frame through its own paintEvent (`QWidget::render` into an image,
  synchronous on every platform); a paint-event counter on the roll must have advanced, otherwise the sample fails.
  The plan named `QWidget::repaint()`; on the offscreen test platform repaint-ended samples took about 0.02 ms, which
  suggested no paint had happened (not confirmed), so render with the counter is used everywhere.
- Commit: the dragged note's start in the document differs from its start before the press (a whole-song byte compare
  of a 1M-note song per sample was not used); durable flush: the revision sequence is exactly one higher than before
  the press; undo: the note's start is back to its original value.

### Earlier attempts (kept as evidence)

- First native run: the benchmark's own effect checks failed on dense songs - presses on overlapping notes open the
  MG-415 pick list instead of selecting, and an undo after a refused drag undid the seed version. Points are now
  unambiguous body presses (exactly one hit candidate) and undo only follows a successful commit.
- Second run: stopped after about 70 minutes in the notes1m part (20 drags x 3 runs, every commit and undo storing a
  full 1M-note version); notes1m now uses 3 drags per run (`latency-stopped-run.log`).

### Limits

- Excludes OS input queueing and display presentation; real end-to-end latency is larger.
- "Commit (visible)" includes the synchronous durable store of the studio's current gesture path; it is reported as
  measured, not split.
- This host is not a designated reference host (owner-pending).

### Drag-release fix (MG-547 prerequisite, 2026-12-01)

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

## MG-546 Database scale

Sources: S758 (SQLite, EXPLAIN QUERY PLAN), S759 (SQLite, query optimizer overview); S750 reused for peak memory.
Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S758 EXPLAIN QUERY PLAN | SCAN reads all rows, SEARCH a subset via index/rowid; TEMP B-TREE means a sort; format not stable | The engine's own plan shows whether a lookup stays bounded as history grows | Timing at two sizes only; reading the schema | `perf.workspace_scale_smoke`, `perf.workspace_scale_record` |
| S759 Optimizer overview | Equality on a left-most index prefix; ORDER BY satisfied from an index skips the sort | Index (equality column, order column) removes scan and sort | Query rewrites; in-memory caches | `test_workspace_schema.py` 0007 test |

### What was found and fixed

On schema 6 (`.autonomy/evidence/MG-546/red-phase.log`) four store lookups on tables that grow with history read or
sorted the whole table: the latest checkpoint of a branch (temporary sort of all its checkpoints), the latest event of a
kind (scan of all events; run at every open for the durability event), proposals by status (scan) and the newest
decisions (scan plus sort). Migration `0007_history_indexes.sql` (additive: four indexes, nothing else; pinned by
SHA-256; schema version 7) makes all 19 profiled statements search an index or key, or page in key/index order with a
LIMIT; the only remaining temporary sort orders the task dependencies of one session (bounded by that session).
Existing schema-6 and schema-4 workspaces upgrade in place with unchanged rows (`test_workspace_schema.py`,
`test_workspace_sqlite`).

Migration numbering: 0007 was free on main at the time; if another branch also adds a 0007, the lead renumbers at
merge (migrations are matched by version and pinned by hash).

### Measured on this host (`.autonomy/evidence/MG-546/scale.json`, `scale.log`)

Intel Core i9-14900K, Windows 11, Qt 6.11.1 with SQLite 3.53.0, Release; CPU load 0.23 before / 0.31 after. Versions of a
300-note, 16-bar seven-track song; one session per 50 versions, one task and candidate per version, a proposal and
decision every tenth.

| | 1,000 versions | 5,000 versions |
|---|---:|---:|
| build (s) | 4.7 | 22.9 |
| database file (MB) | 15.6 | 76.5 |
| open (ms) | 1.31 | 1.35 |
| history page of 100, p95 (ms) | 2.11 | 2.07 |
| old version, verified read, p95 (ms) | 0.69 | 0.94 |
| latest checkpoint, p95 (ms) | 0.028 | 0.050 |
| tasks of a session, p95 (ms) | 0.16 | 0.32 |
| candidate by id, p95 (ms) | 0.028 | 0.052 |
| pending proposals page, p95 (ms) | 0.78 | 1.23 |
| decisions page, p95 (ms) | 0.19 | 0.19 |
| events page, p95 (ms) | 0.14 | 0.13 |
| commit of one version, p95 (ms) | 3.60 | 3.73 |
| peak working set of the probe (MB) | 18.1 | 20.2 |
| write-ahead log, max during build (MB) / after TRUNCATE fold | 4.2 / 0 | 4.3 / 0 |
| rows identical after reopen, fold, maintenance; versions verified | yes; 1,001 | yes; 5,001 |

Peak memory ratio 5,000 / 1,000 = 1.117 (bound 1.25: met). The write-ahead log stays near 4 MB because the engine's
automatic fold runs during building; an explicit TRUNCATE empties it. No row of any history table was removed.

### Tests

- `perf.workspace_scale_checker` (fixtures, negatives: a scan, pruned history, non-empty log after the fold, a wrong
  memory label), `perf.workspace_scale_smoke` (60 and 120 versions built fresh; every statement must be indexed - this
  is the plan check the plan called perf.workspace_scale_plans), `perf.workspace_scale_record` (the recorded report),
  `test_workspace_schema.py` (0007 pinned, additive, upgrade with unchanged rows, plans use the new indexes),
  `core.workspace_schema_standalone`, `test_workspace_sqlite` (schema-4 workspace upgrades to 7).

### Limits

- One host; the song is small per version so 5,000 full versions fit in 76 MB; larger songs grow the file linearly
  per version (content-addressed blobs; MG-548 covers memory/storage budgets).
- Plan text depends on the SQLite version (recorded); the check tolerates wording.
- Two lookups still grow mildly with history (tasks of a session 0.16 -> 0.32 ms, pending proposals 0.78 -> 1.23 ms)
  although their plans search indexes; not investigated further.

## MG-547 Async jobs

Sources: S815 (Qt QThreadPool), S816 (Qt Threads and QObjects), S817 (Win32 TerminateThread); the cooperative-cancellation design follows the C++20 stop-token model (not recorded as a source: the range allocated to this branch was exhausted).
Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S815 QThreadPool | start() queues without a documented bound when threads are busy; tryStart never queues; tryTake removes an unstarted runnable | A job list needs a bounded queue that refuses at once and removable waiting jobs; an own Qt-free pool provides both and is testable in the core-only build | QThreadPool + tryTake (no bound, Qt in core); std::async (unbounded threads) | `core.jobs_standalone` |
| S816 Threads and QObjects | widgets only on the main thread; queued calls and posted events run in the receiver's thread | Workers report back by queued calls; the UI thread only paints and processes input | blocking waits on futures (freeze); polling timers | `test_async_jobs`, `test_studio_autosave` |
| (not recorded) C++20 stop-token model | cooperative cancellation: the body polls and decides when to stop | per-job shared flag; cancel latency depends on the polling interval | jthread (equivalent), pre-emption (S817) | cancel latency in `core.jobs_standalone` |
| S817 TerminateThread | killing a thread leaves locks and process state inconsistent | never kill workers; shutdown cancels waiting jobs, flags running ones and joins | kill on timeout (rejected) | shutdown checks |

### What was built

- `mg::jobs::JobScheduler` (mg_core, `include/midigenesis/core/jobs.h`): 1..16 workers (default clamp(logical
  processors - 1, 1, 4) = 4 here), 1..4096 waiting jobs (default 64), refusal `jobs.queue.full` / `jobs.stopped`,
  priorities interactive > normal > background with FIFO inside, per-job cancel flag, counters, shutdown.
- Thread roles: `registerUiThread()` (studio `main`), `onUiThread()`, `noteUiThreadEntry()` and violation counters.
- Studio `JobManager` (compose, plan with Claude, plan with a local model) runs on the scheduler instead of the
  process-wide QtConcurrent pool: "queued" until a worker starts the job; a cancelled waiting job never runs; a refused
  start shows "failed" with the reason; destruction cancels and joins.
- `guardedPostJson` (the single provider transport) refuses on the registered UI thread with `net.ui_thread` before
  any policy, lookup or network object; `gen::composeSong` records entries on the UI thread.
- Two GUI actions sent their provider request on the UI thread and would now be refused: Models > Test connection and
  the provider studio's check. Both run the request on a worker thread (`off_ui_thread.h`) while the UI thread keeps
  painting (input excluded until it returns); the budget approver and account notices are marshalled back to the
  widget's thread.
- The drag-release durable store (separate fix commit) already runs on the workspace writer thread.

### GUI call-site audit (source review of this tree)

| Call site | Thread after MG-547 |
|---|---|
| MainWindow compose / plan with Claude / plan with local model (`startComposeJob`, `startProviderComposeJob`) -> `composeSong`, provider chain | job worker (JobManager scheduler) |
| Composer session coordinator (`ComposerSessionService::runAsync`) -> role providers | QtConcurrent worker (unchanged; its own bounded role pool, MG-374) |
| ModelManager::testConnection -> provider chain | short-lived worker (`runOffUiThread`) |
| ProviderStudio check -> provider chain | short-lived worker (`runOffUiThread`) |
| Generator browser preview (`gen::previewStrategy`, one strategy over the current song) | UI thread (not a full-song generation; not guarded; listed as a remaining item) |
| Manual edit durable store | workspace writer thread (debounce > 0); synchronous only for pause 0 and explicit actions (undo, approval, export, close) |

### Measured on this host (`.autonomy/evidence/MG-547/`)

Intel Core i9-14900K, 32 logical processors, Windows 11, Qt 6.11.1, Release; other agents were building on the host
during the runs (load not controlled).

- Bounds (3 workers, 5 waiting): peak running 3 (by the scheduler's counter and by the bodies themselves), peak waiting
  5, the sixth submission refused in 0.001 ms.
- Priority: start order i1 i2 n1 n2 b1 b2.
- Cancel before start: 20 cancelled, 0 bodies ran.
- Cancel running (body polls every 1 ms, 50 jobs): cancel-to-stop p50 15.7 ms, p95 16.1 ms, max 33.9 ms (second run:
  15.7 / 16.1 / 17.3 ms). The ~15.6 ms floor is the Windows default timer resolution of `sleep_for(1 ms)` inside the
  body, not the scheduler.
- Shutdown with 2 running and 3 waiting: joined in 0.14 ms (second run 15.9 ms, the same timer floor); 0 waiting bodies
  ran.
- Studio job list: UI event-loop turnaround with 3/3 workers busy and 3 waiting, 200 samples: p50 0.004 ms, p95
  0.005 ms (offscreen test platform); cancel of a running job shown as cancelled after 62 ms; destruction with 2
  running and 3 waiting 16 ms.
- Transport on the registered UI thread: refused `net.ui_thread`, 0 network objects, 0 host lookups.
- Compose job end to end and an off-UI-thread durable edit under saturated workers: 0 UI-thread generation entries.

### Limits

- Cancellation is cooperative: a provider request already in flight ends at the transport's 25 ms cancel poll; a
  generator that never polls finishes its current step.
- The job list's turnaround figure is measured on the offscreen platform without painting a large song; the studio's
  paint costs are MG-544's frame-budget numbers.
- Strict priority can starve background work under constant interactive load (no aging); no background work is
  scheduled through the job list today.
- Generator-browser previews still run on the UI thread (single strategy, not measured here).

## MG-548 Memory budgets

Sources: S750 (Microsoft PROCESS_MEMORY_COUNTERS_EX, recorded by MG-542), S818 (Microsoft Memory Limits for Windows releases).
Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S750 PROCESS_MEMORY_COUNTERS_EX | PrivateUsage = the process's commit charge (private memory committed); PeakWorkingSetSize = peak working set | Commit before/after an action measures what a long session exhausts; compare with an element-storage estimate | heap walks; working set only | `memory_budget_bench`, `perf.memory_budget_record` |
| S818 Memory limits | 64-bit user address space is 128 TB; physical memory depends on the edition (128 GB Home, 2 TB Pro) | installed memory, not address space, bounds the studio, so caps are owner-set byte budgets | fraction of RAM; no caps | `core.memory_budget_standalone`, `test_memory_budget` |

### What was built

- `mg::MemoryBudget` (mg_core): undo-history cap (default 512 MB) and rendered-audio cap (default 256 MB), each 16 MB to
  64 GB (`memory.options`), from settings in megabytes; `estimateBytes(Composition)` (element storage).
- Legacy `UndoHistory` byte cap: oldest steps dropped while the estimated bytes exceed the cap, the current state always
  kept (alone if one copy is larger than the cap), dropped steps counted; the step limit (200) unchanged.
- Studio: `memory/undoHistoryMb` and `memory/renderCacheMb` read at window start; invalid values keep the defaults and
  say so; the cap applies to the legacy history, the audio cap to the transport's render cache (MG-518); plain status
  notices when undo steps were dropped or a render was too large to keep. A song workspace keeps no song copy per
  version (durable history), so the history cap does not apply there.

### Measured on this host (`.autonomy/evidence/MG-548/memory.json`, `memory.log`)

Intel Core i9-14900K, 32 logical processors, Windows 11, Qt 6.11.1, Release, offscreen platform; load 0.50 before /
0.24 after (other agents building). Bytes; MB = 10^6 bytes.

| Case | one song copy: estimate / measured (factor) | scene | workspace: retained over 2nd half / limit | workspace peak above start | legacy history after 30 edits (12 for 1M): uncapped / capped (cap) |
|---|---|---|---|---|---|
| song160 (7k notes) | 0.51 / 0.51 MB (1.005) | 0.85 MB | 1.37 / 1.52 MB (60 versions) | 11.8 MB | 15.7 / 15.7 MB (16.8 MB; below the cap) |
| notes100k | 7.2 / 4.7 MB (0.652) | 4.3 MB | 1.03 / 14.1 MB (60 versions) | 95.7 MB | 223 / 21.6 MB (25.2 MB), 0 cap violations |
| notes1m | 72.0 / 72.2 MB (1.002) | 85.4 MB | 9.3 / 144 MB (40 versions) | 569 MB | 936 / 216 MB (252 MB), 0 cap violations |

- Song workspace: no song copy is retained per stored version - the floor of private bytes over the second half rose
  1.0 MB (notes100k, 30 versions) and 9.3 MB (notes1m, 20 versions), against 7 MB and 72 MB for a single copy. The
  series is a sawtooth: transient memory of each store (serialization of the whole song) accumulates for several
  versions (peaks 96 MB at 100k, 569 MB at 1M) and is released; this was found by the first two runs, whose slope
  criteria flagged growth (`memory-first-run.log`, `memory-second-run.log`), and is the reason the record uses the
  floor. The peak is real transient memory and matters on small machines (limit item below).
- Legacy history without a cap holds one copy per step: 223 MB after 30 edits of notes100k, 936 MB after 12 edits of
  notes1m (O(notes x steps), up to 200 steps). With the cap the history stays at or below it (0 violations).
- Rendered audio: song160 renders 321 s = 113 MB of samples (21.2 MB per minute); a 16 MB cache refused it (played,
  not kept).

### Limits

- Private bytes include allocator retention: a song-copy delta can come out below the estimate when freed memory of the
  same process is reused (notes100k factor 0.65 in the recorded run, about 1.0 elsewhere).
- The workspace series is a sawtooth: transient memory rises for several stored versions and is released; the retained
  floor is the measure, the peaks are reported. The release cadence was not attributed to a specific component.
- The shown song and the stored head can be two copies after an off-thread store (MG-547 fix): a constant factor, not
  per version.
- Rendered audio of a 5-minute song is about 113 MB as float samples; with the default 256 MB cap two such renders fit.
- Measured on one host with other agents' builds running; not a reference host.

## MG-550 Startup/resume performance

Sources: S756 (Nielsen, response-time limits; reused from MG-545) and S751 (GetSystemTimes, host load; reused from
MG-542). No new source IDs: the range allocated to this branch was used up after the ID collision noted in
async-jobs.md.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S756 Nielsen | about 1 s keeps the flow; beyond about 10 s progress feedback is needed | named open phases with a fraction, shown from 0.5 s, so slow opens always show what is happening and fast ones do not flash a dialog | busy cursor only; per-byte progress (not available for the head read) | `test_open_progress`, studio wiring |
| S751 GetSystemTimes | idle/kernel/user time over all processors | record host load with every timing | none | report metadata |

### What was built

- `ws::OpenPhase` (mg_core): lock, database, head, recovery_scan, recovery, session_start, services, done; person-facing
  text; fraction; cancellable = before session start (Recovery only at its start, before its marks are written).
- `StudioDocument::attachWorkspace(dir, title, observer)`: the observer is called before each phase and with Done; a
  cancel request during a cancellable phase returns `doc.open.cancelled`, releases the project lock and writes nothing;
  later requests are ignored (recovery marks and the session start are single committed steps).
- Studio: a progress dialog after 500 ms (window-modal, accessible name, Cancel only while cancellable) and the status
  "Opening the song workspace was cancelled; nothing was changed."
- `startup_resume_bench` (schema `mg.startup.resume.v1`) with checker, fixtures, smoke and record.

### Measured on this host (`.autonomy/evidence/MG-550/startup.json`, `startup.log`)

Intel(R) Core(TM) i9-14900K, 32 logical processors, 64 GiB, Windows 11, Qt 6.11.1, Release, offscreen platform, temporary folder on the system drive (not a network share); 5 runs per row; load 0.971 before / 1 after (other agents building: a loaded host). The first run (startup-first-run.*) measured song160 open p95 790 ms against 127 ms here: run-to-run spread on this host is large.

| Case | Operation | p50 ms | p95 ms | Longest phases (median ms) | Status |
|---|---|---:|---:|---|---|
| song160 | open | 109.3 | 127.2 | services 51, head 21, recovery_scan 20 | ok |
| song160 | open_after_unclean | 126.8 | 226.2 | services 46, recovery_scan 24, recovery 23 | ok |
| song160 | import_mgproj | 55.8 | 68.3 | - | ok |
| song160 | import_smf | 3.6 | 10.9 | - | ok |
| song160 | import_archive | 1170.1 | 1798.8 | - | ok |
| notes100k | open | 849.0 | 1248.7 | head 402, recovery_scan 384, services 49 | ok |
| notes100k | open_after_unclean | 1618.0 | 1923.1 | recovery_scan 514, head 497, recovery 459 | ok |
| notes100k | import_mgproj | 1247.1 | 1749.8 | - | ok |
| notes100k | import_smf | 70.1 | 167.2 | - | ok |
| notes100k | import_archive | 8531.0 | 9149.6 | - | ok |
| notes1m | open | 13728.3 | 14804.0 | recovery_scan 6827, head 6736, services 94 | ok |
| notes1m | open_after_unclean | 39375.8 | 71714.2 | head 16879, recovery_scan 12143, recovery 7024 | ok |
| notes1m | import_mgproj | 1099.5 | 1222.4 | - | failed (json.too_large: JSON input exceeds byte limit) |
| notes1m | import_smf | 895.8 | 1297.7 | - | ok |
| notes1m | import_archive | 34949.8 | 38088.4 | - | ok |

Findings:

- Importing a 1,000,000-note .mgproj fails outright (`json.too_large`: the JSON reader's byte limit); the row is failed, not measured. Blocker for MG-551.
- Open time is dominated by reading the head song and the recovery scan, which reads the head again (both about 6.8 s median for notes1m, about 0.4 s for notes100k); removing the duplicate read is the obvious next optimisation and is not done here.
- Archive import takes 1.2 s (song160) to 35 s (notes1m) median, with no progress or cancel.
- notes1m open after an unclean session: p95 71.7 s is one outlier of 5 runs on a fully loaded host (p50 39.4 s).
- No target is claimed: the spec sets no numeric open budget; progress appears after 0.5 s (S756).

### Limits

- The phases still run on the UI thread: the dialog is repainted between phases, not during one; the longest phase is
  the head read of a large song (see the table) and the window does not process input during it.
- Archive import gets no progress or cancel in this feature; its own validation gates (MG-354) are unchanged.
- Cancellation guarantees "nothing written" for existing current-schema workspaces; creating a new workspace or a
  schema upgrade happen inside the Database phase (MG-352 safety copy for upgrades).
- In-process repetitions: file-system caches are warm after the first run (cold-start opens are slower); measured on
  one host with other agents' builds running.

## Shorter observed results

### MG-529 Accessible naming

(Results (automated))

- Window: 296 actionable controls checked, 0 defects. Dialogs (wizard, extensions, keyboard shortcuts, consent): 29 controls, 0 defects.
- MG-302 inventory: 0 of 185 controls without an actionable spoken name. The inventory found one extra case that the scan treats as internal: the line edit inside the shortcut key editor, which is now named.

### MG-323 SQLite adapter

Observed on this host (test output, 2026-11-30): effective engine through Qt 6.11.1 QSQLITE = SQLite 3.53.0; Python
oracle engine = 3.49.1. Not measured: process-kill, I/O-fault and power-cut behaviour (later recovery features).
Disk-full and permission errors are mapped from SQLite result codes. They were not reproduced on a real full disk.

### MG-324 Single writer queue

Observed on this host (2026-11-30, test output, generous bounds rather than performance claims): in-memory store, 100
commits from 4 clients with 168 stale retries. The maximum submission latency while a 300 ms job ran was 0.002 ms. The
worst gap of a 5 ms heartbeat loop under writer load was 16.1 ms. SQLite store: 45 commits from 3 clients with 3
concurrent readers taking 1552 snapshots.

### MG-325 Per-project locking

Observed on this host (2026-11-30, test output): after the holder process was killed, the next open became the writer
in 19 ms. The 5 s retry bound was not needed. Not covered: network shares and cloud-sync folders (out of scope per ADR
R3-0001).

### MG-326 Read models

Observed on this host (2026-11-30, test output): 3528 concurrent model loads during 60 publications, with 0 torn or
unverifiable models. This is a count from one run, not a performance claim.

### MG-338 Atomic revision commit

(Observed result (this host, 2026-11-30))

The approval commit (attached MGL plan, approve decision, proposal approval) executes 25 statements after BEGIN
IMMEDIATE, the last being COMMIT. The fault matrix ran 50 faults (25 statements x before/after execution) on identical
deterministic workspaces; Python's sqlite3 3.49.1 classified 49 files as exactly the pre-commit state and 1 as exactly
the post-commit state (the after-execution fault at COMMIT: the commit reached the file and the caller was told it
failed); 0 partial states; integrity and foreign-key checks passed on all 52 files.

### MG-340 Request intent journal

(Observed result (this host, 2026-11-30))

Child process killed with TerminateProcess at three points (after the intent commit, after the dispatch mark, after a
stand-in send that appended to a request log): reopening and recovery added 0 requests in every case; the never-sent
intent could be sent exactly once on request; the dispatched attempts became uncertain and every re-dispatch was
refused; budget usage after reopening equalled the value the child reported before the kill.

### MG-341 In-flight uncertainty

(Observed result (this host, 2026-11-30))

Child process killed with TerminateProcess after a stand-in send: the reopened workspace listed the request as unknown
(billable) with Retry/Abandon and the possible-charge explanation; reopening, recovery and listing added no request; a
retry without acknowledgement and a retry by an agent were refused; the acknowledged retry recorded a linked intent and,
when dispatched, added exactly one request; neither the old nor the new attempt could be dispatched again. After a kill
following the intent only, the request was listed as never sent with Send/Abandon; abandoning it counted nothing.

### MG-342 Manual edit autosave

(Observed result (this host, 2026-11-30))

Core check with simulated milliseconds: one edit stored at exactly 500 ms and not before; a burst of 10 edits stored as
1 version; continuous edits every 300 ms stored at first + 2000 ms; 500 preview updates over 10 simulated minutes caused
0 commit attempts; the badge named the stored head at every checked step; an injected commit failure kept the edit and
was stored by an explicit retry; a locked-note edit and a read-only store were refused without a failure. The studio test
ran on a real SQLite workspace with the document's timer (see .autonomy/evidence/MG-342/).

### MG-343 Periodic checkpoint

(Observed result (this host, 2026-11-30))

Core check with simulated milliseconds: a clean scheduler wrote 0 checkpoints over 120 s; a dirty draft was written at
exactly 10 s and not before; 60 s of typing every 100 ms gave 6 checkpoints; stage, close and manual reasons were stored
at once; an injected commit failure kept the draft dirty with a sticky error and paused paid work until the next
interval's checkpoint succeeded; a read-only store refused without pausing; reserved keys were refused; the autosave
stored an edit at 500 ms while 60 s of ticks added no version. Studio test on a real SQLite workspace: see
.autonomy/evidence/MG-343/.

### MG-344 Checkpoint compaction

(Observed result (this host, 2026-12-01))

Real SQLite files: 300 versions plus draft checkpoints; a passive fold with no readers folded every journal page and a
reset fold left a 0-byte journal; the content hash of every version and the branch and event counts were equal before
and after, read through an independent read-only connection. With a second connection holding an old snapshot the
request returned in under 50 ms, an edit committed during maintenance, the reset fold reported deferred and "journal
large" (warning size 1 byte in the test), the reader still saw its old snapshot, and after it closed the next run reset
the journal. The core check showed the same contract with a scripted store (one queued request, busy errors deferred,
save status unchanged). See .autonomy/evidence/MG-344/.

Process-level only; no power-cut or hardware claim. Timing of the request is measured on this host only. The
maintainer does not shrink the main database file (no VACUUM) and does not remove old draft checkpoints (retention is
out of scope).

### MG-345 Graceful shutdown

(Observed result (this host, 2026-12-01))

Core (memory store): the dispatch hook ran before any write; a pending edit and a draft were stored and the close
checkpoint named the stored head; with tasks running (one with a recorded dispatch intent) the close moved them to
interrupted and uncertain, left queued tasks and a saved candidate unchanged, interrupted the session, and a second
close moved nothing; an injected failure at the edit store or at the close checkpoint gave "not clean" with no close
record and nothing deleted; a locked-note edit was reported but the close stayed clean; a read-only store wrote nothing.
Studio (real files): see .autonomy/evidence/MG-345/.

### MG-346 Startup recovery

(Observed result (this host, 2026-12-01))

Core (memory store, simulated stop = objects abandoned without the close sequence): dirty with reasons, the scan wrote
nothing, the reported head, drafts, pending proposal and next task matched what existed before the stop; Recover moved
the running task with a dispatch intent to uncertain and the other to interrupted, listed the lost request for an
explicit decision, kept score, drafts and proposal and sent nothing; a normal close gave clean, a close that interrupted
a task gave interrupted, versions stored after the close gave dirty; a read-only opener could scan but not recover.
Studio (real files): see .autonomy/evidence/MG-346/.

### MG-347 Backup creation

(Observed result (this host, 2026-12-01))

See .autonomy/evidence/MG-347/ for raw logs: 106 versions (the last five only in the write-ahead journal while a second
reader held an older snapshot) were backed up and verified in 36 ms; the manifest equalled the recomputed one; the copy opened
in a new folder had every live version with the same content hash and the same head; transcript rows were scrubbed by
default and kept on request; a byte-flipped copy and a tampered manifest were rejected; a backup was refused while a
write transaction was open; the live workspace was not written.

### MG-348 Backup scheduling

(Observed result (this host, 2026-12-01))

See .autonomy/evidence/MG-348/ (simulated clock in the core check; real files in the studio test).

### MG-349 Restore verification

(Observed result (this host, 2026-12-01))

See .autonomy/evidence/MG-349/: a 31-version workspace restored into a new folder with identical versions and head while the original and the backup stayed byte-identical; flipped bytes, truncation, an altered manifest, removed content with a matching manifest and a newer schema were all refused with no folder left; damaged version content that passes the engine checks was refused by the version decode (core check).

### MG-350 Disk failure handling

(Observed result (this host, 2026-12-01))

See .autonomy/evidence/MG-350/.

### MG-375 Full song workflow

Result of the mock comparison (scripted mocks, not models; evidence `.autonomy/evidence/MG-375/`): with identical
scripts both variants produce the same final draft (equal content hash; every metric delta 0), the same 28 repair
turns (the scripted error schedule), 168 versus 336 calls and 252 000 versus 504 000 tokens (illustrative cost
estimate). This validates the harness and shows the token cost of one extra tool turn per request; it says nothing
about whether tools help a real model. The real Claude/Qwen comparison is **pending owner approval (MG-375 real
gate)**: it needs an approved budget and was not run.

### MG-376 Session integration gate

Gate result (mock-free, offline; evidence `.autonomy/evidence/MG-376/`): for the guided, collaborative and autonomous
modes, on the in-memory store and on a real SQLite file with real close and reopen: identical task ids and keys and
byte-identical committed versions after the crash; the dispatched request becomes unknown (no re-send, census
unchanged); recovery is idempotent; a person-only provider switch creates assignment version 2 (agent and invalid
profile refused); abandoning the unknown request and resuming send nothing; a stale result never overwrites the
person's edit; main is untouched in collaborative and autonomous mode; a read-only second instance computes recovery
without storing it.

### MG-410 Track palette

(Measured (computed by tests, not claims about people))

- Palette contrast and dE: printed by `core.pianoroll_palette` and recorded in .autonomy/evidence/MG-410/verification.log.
- Label ink (black or white) minimum contrast over all palette colours, themes and context blends: about 4.59:1.
  Theme text tokens would reach only about 3.89:1 in the dark theme, hence black/white ink.

### MG-549 Render fallback

The test host runs the offscreen platform without an OpenGL context; context loss is simulated through the existing
MG-429 hook and a remote session through an injected reader; the GL surface is not created in these tests (decision
logic only). Results: a drag spanning the simulated loss committed the same song (canonical JSON equal) as the raster-only control, with equal selection, viewport and accessible note list; exactly one fallback notice, none for a second loss or with the preference Off; the injected remote session was detected 1,787 ms after it began (2 s interval); no automatic return after it ended; the studio posted the sentence as a polite alert (AlertKind::Rendering).

### MG-430 Large-score indexing

- Measured on this host only (shared machine: other agents' builds were running; numbers vary between runs).
  The design targets of AutoCreator section 7 are compared in .autonomy/evidence/MG-430/verification.log, not claimed.

### MG-497 Candidate browser

- Listing reads every candidate event (bounded by the store's event scan limit); 500 candidates were measured within
  the bound on the build host only.

### MG-513 Tempo and meter playback

Method: the reference fixture `tests/fixtures/tempo_map/reference_v1.json` (5 cases, 35 probes, 18 inverse probes) was produced with a scratch calculation that accumulates time one tick at a time. That is deliberately a different algorithm from the oracle's segment sums. The key probes (for example 1440 ticks → 2 000 000 µs, and tick 2650 → `2.4.10` in 4/4 then 7/8) were also checked by hand. The committed oracle recomputes every value independently.

### MG-536 Reduced motion

(Finding during implementation)

The first object scan found 47 animation objects in the classic window, all with target `QDockWidget/geometry`. They
are the main window's dock-layout animators. They always exist, stay stopped, and run only while the window is
animated, which reduced motion turns off. The scan therefore reports running or paused animations, not every animation
object. A planted running animation and an indeterminate busy indicator are both reported.

A second finding: `QApplication::isEffectEnabled` is false for every effect while `UI_General` is off. Reduced motion
now switches `UI_General` together with the 6 effects.

### MG-559 Crash after dispatch

- The scripted answer's reported usage is a test value; the accounted figures (13130 micros reserved, 1600 micros
  settled) follow the test price table, not any real tariff.

## Known limits from retired notes

- **Very long positions (MG-422):** `TimeMap::tickToBar` returns the bar as an `int`. Near 2^40 ticks and with short
  meters the bar number can overflow. Pasting checks the range in ticks and isn't affected.
- **Contrast ratios (design system):** they hold for flat colours only. Anti-aliasing, opacity and display calibration
  aren't modelled.

### How the track colours were chosen (design system)

Candidates: every sRGB colour on a 17-step grid with contrast ≥ 3.2 against all canvas colours of the theme and
CIELAB chroma ≥ 25 (light: L* ≥ 30; dark: L* ≤ 86). Greedy farthest-point selection from a seed (light #0055BB,
dark #77AAFF) maximising the minimum ΔE76 over normal, protan, deutan and tritan views. Results: light minimum ΔE
16.2, dark 17.9 (recomputed by the checker). The values are this project's own; the search script was a one-off
agent tool and is described here rather than committed; the committed checker independently verifies the result.

## Gates, walkthroughs and runbooks

### Performance gate: recorded runs (MG-551)

Host: Intel Core i9-14900K, 32 logical processors, 64 GiB, Windows 11 (26H2, kernel 10.0.26300), Qt 6.11.1, MSVC Release build of revision 8c44571e plus the MG-551 working tree. Not a designated reference host: every result holds for this host and these settings only. Other agents were building on the host throughout (load near 1.0 in most reports).

Manifest: `gate-manifest.json` (60 metrics, baselines from the reports of MG-542, MG-544, MG-545, MG-546, MG-548 and MG-550). Rule: time regresses above baseline x 1.5 + 5 ms, memory above baseline x 1.25 + 16 MiB, only on the same host and the same settings.

#### Run run-20261201T175404Z (full)

All six benchmarks, exit 0 except startup_resume_bench (exit 1: the 1,000,000-note .mgproj import fails, a recorded failure). The frame and interaction reports were measured while another agent's frame_budget_bench ran (13:03-13:06 and from 13:07:03 local time); they are labelled contaminated and not compared. Regressions: none. Missing: none. Comparable rows: workspace scale, memory budgets and startup/resume (same host and settings); studio rows are 'different settings' (offscreen platform vs the windows-platform baseline).

| Metric | Value (ms; bytes for memory rows) | Baseline | Target result on this host | Comparison |
|---|---:|---:|---|---|
| studio.paint.p95 | 24.08 | 19.37 | - | different settings |
| studio.edit.p95 | 324.6 | 229.4 | - | different settings |
| studio.save.p95 | 5.494 | 5.502 | - | different settings |
| studio.open.p95 | 1304 | 72.44 | - | different settings |
| studio.generate.p95 | 46.16 | 13.16 | - | different settings |
| studio.playback.p95 | 27.05 | 10.26 | - | different settings |
| scale.v1000.open | 1.508 | 1.308 | - | same host, loaded host |
| scale.v1000.peak_working_set | 1.908e+07 | 1.899e+07 | - | same host, loaded host |
| scale.v5000.open | 2.331 | 1.351 | - | same host, loaded host |
| scale.v5000.peak_working_set | 2.12e+07 | 2.121e+07 | - | same host, loaded host |
| memory.song160.retained_growth | 1.565e+06 | 1.368e+06 | - | same host, loaded host |
| memory.song160.capped_history | 1.567e+07 | 1.567e+07 | - | same host, loaded host |
| memory.notes100k.retained_growth | 7.496e+05 | 1.032e+06 | - | same host, loaded host |
| memory.notes100k.capped_history | 2.16e+07 | 2.16e+07 | - | same host, loaded host |
| memory.notes1m.retained_growth | 5.153e+06 | 9.261e+06 | - | same host, loaded host |
| memory.notes1m.capped_history | 2.16e+08 | 2.16e+08 | - | same host, loaded host |
| startup.song160.open.p95 | 68.44 | 127.2 | - | same host |
| startup.song160.open_after_unclean.p95 | 79.59 | 226.2 | - | same host |
| startup.song160.import_mgproj.p95 | 43.16 | 68.34 | - | same host |
| startup.song160.import_smf.p95 | 8.739 | 10.85 | - | same host |
| startup.song160.import_archive.p95 | 1324 | 1799 | - | same host |
| startup.notes100k.open.p95 | 769.1 | 1249 | - | same host |
| startup.notes100k.open_after_unclean.p95 | 1350 | 1923 | - | same host |
| startup.notes100k.import_mgproj.p95 | 1414 | 1750 | - | same host |
| startup.notes100k.import_smf.p95 | 84.44 | 167.2 | - | same host |
| startup.notes100k.import_archive.p95 | 5908 | 9150 | - | same host |
| startup.notes1m.open.p95 | 1.05e+04 | 1.48e+04 | - | same host |
| startup.notes1m.open_after_unclean.p95 | 1.209e+04 | 7.171e+04 | - | same host |
| startup.notes1m.import_smf.p95 | 704.7 | 1298 | - | same host |
| startup.notes1m.import_archive.p95 | 1.579e+04 | 3.809e+04 | - | same host |

Loads: studio load 1 before / 1 after; scale load 0.554 before / 0.9589 after; memory load 0.8993 before / 0.4227 after; startup load 0.422 before / 0.316 after.

Note: studio open p95 1.30 s (p50 216 ms) against the 72 ms baseline is not counted (other platform, load 1.0) but is far outside the allowance; it should be re-measured on a quiet host before it is dismissed as noise.

#### Run run-20261201T183644Z (frame and interaction rerun)

Rerun of the two contaminated reports with no other benchmark running (host still loaded by builds: frame load 1 before / 1 after, interaction load 1 before / 0.9856 after). The other four reports were not run (reported as not measured). The OpenGL renderer is now the hardware NVIDIA RTX A6000 (the MG-544 baseline had software llvmpipe in a remote session), so frame rows are 'different settings'; interaction runs offscreen (baseline: windows platform).

| Metric | Value (ms; bytes for memory rows) | Baseline | Target result on this host | Comparison |
|---|---:|---:|---|---|
| frame.song160.scroll.raster.p95 | 2.497 | 0.4995 | met <= 16.7; met <= 33 | different settings |
| frame.song160.scroll.accelerated.p95 | 26.61 | 1.956 | - | different settings |
| frame.song160.zoom.raster.p95 | 6.421 | 2.5 | met <= 16.7; met <= 33 | different settings |
| frame.song160.zoom.accelerated.p95 | 51.62 | 16.92 | - | different settings |
| frame.song160.overlay.raster.p95 | 1.999 | 0.9103 | met <= 16.7; met <= 33 | different settings |
| frame.song160.overlay.accelerated.p95 | 28.76 | 3.806 | - | different settings |
| frame.notes100k.scroll.raster.p95 | 18.65 | 3.996 | missed <= 16.7; met <= 33 | different settings |
| frame.notes100k.scroll.accelerated.p95 | 44.11 | 28.92 | - | different settings |
| frame.notes100k.zoom.raster.p95 | 35.74 | 33.82 | missed <= 16.7; missed <= 33 | different settings |
| frame.notes100k.zoom.accelerated.p95 | 490.4 | 524.4 | - | different settings |
| frame.notes100k.overlay.raster.p95 | 32.41 | 7.8 | missed <= 16.7; met <= 33 | different settings |
| frame.notes100k.overlay.accelerated.p95 | 89.26 | 32.56 | - | different settings |
| frame.notes1m.scroll.raster.p95 | 106.7 | 36.41 | missed <= 16.7; missed <= 33 | different settings |
| frame.notes1m.scroll.accelerated.p95 | 369.1 | 281.8 | - | different settings |
| frame.notes1m.zoom.raster.p95 | 607.4 | 456.1 | missed <= 16.7; missed <= 33 | different settings |
| frame.notes1m.zoom.accelerated.p95 | 6029 | 3687 | - | different settings |
| frame.notes1m.overlay.raster.p95 | 133.4 | 257.5 | missed <= 16.7; missed <= 33 | different settings |
| frame.notes1m.overlay.accelerated.p95 | 415.1 | 872.2 | - | different settings |
| interaction.song160.click_select.p95 | 1.982 | 0.5124 | met <= 100 | different settings |
| interaction.song160.drag_preview.p95 | 2.307 | 0.5887 | met <= 100 | different settings |
| interaction.song160.commit.p95 | 6.35 | 1.923 | met <= 100 | different settings |
| interaction.song160.store_ui_block.p95 | 12.53 | 0.9884 | met <= 100 | different settings |
| interaction.notes100k.click_select.p95 | 14.25 | 7.837 | met <= 100 | different settings |
| interaction.notes100k.drag_preview.p95 | 16.79 | 10.21 | met <= 100 | different settings |
| interaction.notes100k.commit.p95 | 86.91 | 76.42 | met <= 100 | different settings |
| interaction.notes100k.store_ui_block.p95 | 21.69 | 15.05 | met <= 100 | different settings |
| interaction.notes1m.click_select.p95 | 80.19 | 71.46 | met <= 100 | different settings |
| interaction.notes1m.drag_preview.p95 | 71.24 | 75.9 | met <= 100 | different settings |
| interaction.notes1m.commit.p95 | 557.9 | 688.9 | missed <= 100 | different settings |
| interaction.notes1m.store_ui_block.p95 | 67.91 | 72.08 | met <= 100 | different settings |

#### Follow-up 2026-12-02: 1,000,000-note path (owner "Optimize 1M-note path")

Same host, same settings for every pair below (offscreen interaction and startup, windows platform with the widget off the desktop for frames, hardware NVIDIA RTX A6000 OpenGL). "Before" executables are built from main at 0c98beca (with the 1M .mgproj import fix), "after" from this follow-up; both were run through `scripts/run-performance-gate.ps1 -Only frame,interaction,startup` (and `-Build` for the before executables) into `.autonomy/evidence/MG-551/followup-perf-20261201/{before,after}/`. Other agents built on the host throughout; every run's CPU load (before/after the benchmark) is given, and runs with load above about 0.3 are labelled loaded. The earlier MG-551 runs above are not compared with these (different load and revision).

Changes (see `docs/lab/engineering/rounds/migrations.md`): one head read per open (the recovery scan and Recover reuse the verified head), identical-result validation speedups (no million-node id trees, errors-only envelope check, current score read in place), incremental roll scene with identity-table reuse, lazy proposal fingerprint, draw-list batch memo, and exact border-strip outlines on the raster paint engine.

| Metric (p95, ms) | Before | After | Runs (load) |
|---|---:|---:|---|
| startup.notes1m.open | 4382 | 2555 | before run-20261202T012548Z (0.08/0.08); after run-20261202T023806Z (0.21/0.26, the more loaded run) |
| startup.notes1m.open_after_unclean | 6506 | 2495 | same runs |
| startup.notes100k.open | 589 / 598 | 267 / 285 | interleaved A/B before, after, before, after on a quiet host (load 0.01-0.13), `ab-startup-notes100k/` |
| startup.notes100k.open_after_unclean | 829 / 856 | 271 / 319 | same A/B |
| startup.notes100k.import_mgproj | 731 / 762 | 609 / 677 | same A/B |
| startup.notes100k.import_archive | 5014 / 4803 | 4421 / 4907 | same A/B (no change beyond spread) |
| interaction.notes1m.commit | 334.1 | 171.2 | before run-20261202T012548Z (0.44/0.10); after run-20261202T023806Z (0.06/0.27) |
| interaction.notes100k.commit | 27.73 | 11.23 | same runs |
| interaction.notes1m.click_select | 51.54 | 36.43 | same runs |
| interaction.notes1m.drag_preview | 36.67 | 42.78 | same runs (unchanged path; spread) |
| interaction.notes1m.store_ui_block | 36.99 | 35.22 | same runs |
| frame.notes1m.scroll.raster | 38.2 | 35.29 | before run-20261202T012548Z (0.16/0.52); after run-20261202T023806Z (0.14/0.06) |
| frame.notes1m.overlay.raster | 64.0 | 37.9 | same runs |
| frame.notes1m.zoom.raster | 386.6 | 361.8 | same runs |
| frame.notes100k.zoom.raster | 32.53 | 31.43 | same runs |
| frame.notes100k.scroll.raster | 3.80 | 3.78 | same runs |

Accelerated (OpenGL) rows: the first after run (four fills per outline on the OpenGL engine too) doubled them (song160 scroll 3.4 to 15.5 ms); the strips are now limited to the raster engine and the rerun (run-20261202T043754Z, loaded 0.60/0.51) is back at the before level (song160 scroll 3.0 ms, notes1m scroll 186 ms against 192 ms in before run-20261202T050343Z, load 0.25/0.32). A second before run (run-20261202T030646Z) had interaction and startup at load 0.40-0.77 and is labelled loaded; it is kept as evidence and not used above. Profiles of the slow paths (ad-hoc harness, not kept in the repository): `profile-notes1m-*.txt` (for example the editor refresh after a release 250 ms before, 31-40 ms after; validateEnvelope 655 ms before, 127 ms after on a quiet host).

Remaining misses on this host:
- notes1m commit p95 171 ms still misses 100 ms. What remains at the drag release: the full song copy for the edit (about 12 ms), copying the 15 unchanged tracks of the scene and re-pointing the identity table (about 24 ms), the editor refresh around it, and the frame drawn afterwards (about 35 ms). The store itself runs on the writer thread (MG-547); the writer's own store of a 1M-note version still takes seconds (decode, encode and a second decode after the commit) and so does undo; neither is a gated row.
- notes1m frames: scroll 35 ms (just above 33 ms), overlay 38 ms, whole-song zoom 362 ms; every notes1m row misses 16.7 ms. At whole-song zoom about 900,000 notes are drawn one by one (ghost fills with alpha cannot be merged without changing pixels); meeting the target needs a level-of-detail rendering that changes what is drawn when notes are narrower than a pixel, which this follow-up did not do (it keeps the draw list and the pixels identical).
- notes100k whole-song zoom 31.4 ms meets 33 ms in this pair but sits at the edge (32.5 ms before; 33.9 ms in the loaded after rerun); it misses 16.7 ms.
- notes1m open 2.5 s: the remaining time is one verified decode of the head (JSON parse about 0.5 s, re-encode for the canonical check about 0.4 s, hashing, validation) plus the services; archive import is unchanged.

#### Section 7 targets on this host

- Raster frames (16.7 ms / 33 ms): song160 meets both; notes100k scroll 18.7 ms and overlay 32.4 ms miss 16.7 ms and meet 33 ms; notes100k zoom 35.7 ms misses both; every notes1m row misses both.
- Accelerated path on the hardware GPU: slower than raster in every row here (for example song160 scroll 26.6 ms against 2.5 ms raster); no target is claimed for it on this host.
- Input feedback (100 ms): every song160 and notes100k row meets it (notes100k commit 86.9 ms is the closest); notes1m commit 558 ms misses it.

#### Blockers

- No designated reference host: the 16.7 ms visible-rendering target cannot be claimed beyond 'on this host'.
- The frame-budget baseline (MG-544) measured the accelerated path with software OpenGL (llvmpipe) in a remote session; a run with another renderer or platform is labelled 'different settings' and not compared. GPU reset, Remote Desktop and RemoteFX validation are owner-pending (MG-429, MG-549).
- The studio (MG-542) and interaction (MG-545) baselines were measured on the windows platform; gate runs use the offscreen platform so no window appears on the owner's desktop, so those rows are 'different settings' until an offscreen baseline is recorded (the first offscreen gate run can serve as one).
- Importing a 1,000,000-note .mgproj fails outright (MG-550); not a metric until the import succeeds. Follow-up 2026-12-01: the import now works within the documented project bounds (256 MiB, 12,000,000 JSON elements; `core.project_large_import`); not re-measured, so the row stays failed until the next gate run.
- notes1m interaction commit p95 misses 100 ms (MG-545); notes1m frame p95s miss 33 ms on both paths (MG-544).
- notes100k whole-song zoom misses 33 ms on the raster path (MG-544).
- Archive import takes seconds to tens of seconds on every size (MG-550).
- The baseline host was loaded during most recorded runs (loaded_host true); run-to-run spread is large.

Not gated: MG-543 stress fixtures: the generator's measure mode is a fixture timing log without a report schema; its fixtures are the inputs of the benchmarks gated here. MG-547 async jobs and MG-549 render fallback: Qt-free and GUI CTest checks (core.jobs_standalone, test_async_jobs, core.pianoroll_render_fallback, test_render_fallback) run in the Release suite with their own pass rules; their printed timings are not compared with baselines.

### MG-541 Accessibility gate

Gate over the accessibility phase MG-527..MG-541 in both studio shells: the classic window and the Studio 2.0 shell
(both levels, every workspace page). Automated results come from CTest on the offscreen platform with pinned system
preferences; they describe the software, not people or Narrator speech. WCAG 2.2 criteria are design targets for this
desktop studio (S410), and this report makes no conformance statement. Owner checks are listed as pending; nothing
here reports an owner or human result.

Run: `ctest --preset windows-msvc-release -R "accessibility_gate|accessibility_claims|accessibility_review"`.
Evidence: `.autonomy/evidence/MG-541/`.

#### Automated checks (evidence class: automated)

| Check | Shell or theme | Result | Measured | Test |
|---|---|---|---|---|
| Keyboard traps (Tab and Shift+Tab leave every focusable control) | classic | pass | 171 controls, 0 traps | `test_accessibility_gate` |
| Keyboard traps | Studio 2.0 (2 levels x 5 pages, docks raised) | pass | 205 controls, 0 traps | `test_accessibility_gate` |
| Space presses the focused button; Play/Pause from elsewhere | classic | pass | 67 buttons, 0 without Space | `test_accessibility_gate` |
| Space presses the focused button; Play/Pause from elsewhere | Studio 2.0 | pass | 80 buttons, 0 without Space | `test_accessibility_gate` |
| Accessible names (MG-529 scan) | classic | pass | 0 defects | `test_accessibility_gate`, `test_accessible_naming` |
| Accessible names (MG-529 scan) | Studio 2.0 | pass | 0 defects | `test_accessibility_gate` |
| Colour-only status (MG-532 cue audit) | light, dark, high contrast | pass | 32 states each, 0 colour-only pairs | `test_accessibility_gate`, `test_noncolor_cues` |
| Token contrast, text 4.5:1 and non-text 3:1 targets (MG-533) | light, dark, high contrast | pass | 20 rows each, 0 failing | `test_accessibility_gate`, `test_contrast_audit` |
| Focus order and visible focus (MG-528) | both | pass | see its evidence | `test_focus_traversal` |
| Keyboard-only first song, listening optional (MG-539) | Studio 2.0 | pass | 0 pointer events | `test_first_run_accessibility` |
| Expected announcements match the accessibility tree (MG-540) | both | pass | 21 and 9 rows | `test_accessibility_review` |
| Unsupported accessibility claims in docs, accessibility specs and studio strings | repository | pass | 0 claims | `governance.accessibility_claims` |

Found and fixed by this gate: before MG-541, Space on a focused button ran Play/Pause instead of pressing the button
(67 buttons in the classic window, 27 in the Studio 2.0 shell's first scan; red-phase log). The application-wide
ButtonSpaceGuard now gives Space to the focused, enabled button only.

#### Owner-available checks (evidence class: owner-walkthrough)

| Check | How | Result |
|---|---|---|
| Narrator journeys NR1..NR5 (MG-315 W7, A4, A5, A6) | [accessibility-review.md](../evaluation/accessibility-review.md) | pending |
| High-contrast journeys HC1..HC3 (MG-315 A3) | [accessibility-review.md](../evaluation/accessibility-review.md) | pending |
| Accessibility Insights FastPass (MG-315 A8) | owner installs the tool; nothing downloads automatically | pending |

A tool or screen reader that is unavailable on the owner's machine gives `not performed (reason)`, never pass.

#### Advisory findings and limitations

- The studio does not switch to its High contrast theme when a Windows contrast theme is turned on (MG-540 L5).
- Custom-drawn surfaces (piano roll, timeline) use the studio's token colours, not Windows contrast colours (MG-540 L6).
- The approval inbox with reject is not built yet, so a reject journey cannot be checked (MG-540 L2).
- Dialogs are covered by their own feature tests (MG-528, MG-529) rather than by this gate's trap scan.
- Offscreen key routing matches Windows for Qt widgets; native dialogs (file dialogs) are outside the scan.

### Display scaling and text size (MG-534)

CTest runs `test_dpi_scaling` four times. Each run uses the toolkit scale factor on the offscreen platform at 100%,
125%, 150% or 200% (`test_dpi_scaling`, `_125`, `_150`, `_200`), and first checks that the window's device pixel
ratio equals the requested scale. Each run then checks the following:

- **No clipped critical controls**: the default layout is checked at the normal font and at a 1.5x application font,
  in a 1280x800 logical window (a 1920x1200 laptop at 150%), with every tabbed panel raised in turn.
  - A control fails when it is narrower or lower than its own minimum size hint.
  - A label that neither wraps nor elides fails when it is narrower than its text.
  - The window fails when its default layout needs more than 1280x800.
- **Hit tests and drawing positions**: clicks on the legacy piano roll, the piano key strip, and the arrangement
  timeline's markers and lane headers must select the item drawn there. The rendered pixel at the item's position,
  multiplied by the device pixel ratio, must show the item.

Result (2026-12-01): at all four scales and both font sizes, 407 controls were judged and 0 were clipped. The window
stays at 1280x800. Every hit probe selects the drawn item, and every pixel probe shows it. Logs are in
`.autonomy/evidence/MG-534/`.

What the first run found (red phase):
- The default layout's minimum height was 1,675 logical pixels at the normal font and 2,060 at 1.5x, so the window
  could not fit any common screen. The tall panels were Models (1,027 px), Provider studio (853), Composer workbench
  (606) and Composer session (588), each stacked in the right dock area.
  - Fix: every panel now sits in a frameless scroll area inside its dock. A panel never shrinks below its minimum
    size; it scrolls inside the dock instead.
  - Consequence: in the 1400x900 default window, some Composer workbench controls now start scrolled out of view.
    Before the fix they were "visible" only because the window was taller than the screen. The MG-314 usability
    baseline was re-recorded for this reason (`docs/lab/engineering/rounds/round3/ux/usability-baseline.*`).
- A tab bar's own scroll arrows, sized by the style, appeared as below their minimum size, and their shared name
  "Scroll Right" showed up as a duplicate in the MG-529 naming scan. They are now treated as parts of their tab bar,
  as spin-box arrows already were.

Limitations: the runs use toolkit scaling, not real monitors. Font hinting, moving the window between monitors of
different scale, changing the scale while the studio runs, and the real Windows "Make text bigger" setting are
owner-pending. The layered piano roll is not in the default layout; its hit tests are covered by its own module tests
(concurrent MG-530 work).

### Responsive layout of the Studio 2.0 shell (MG-402)

The Studio 2.0 shell (`--shell=studio2`) keeps every critical control visible, inside the window and unclipped in a
1280x720 logical window, at 100%, 150% and 200% display scale, in every workspace at both levels.

#### What changed

- **Header.** The global transport has its own row under the workspace tabs. Secondary header text (song title,
  branch, revision, drafts, providers, tempo, key, meter, transport state) elides with "..." when the window is narrow;
  the whole text stays in the spoken name and the tooltip. The playhead position and the save state never elide.
- **Shell panels** (track manager, section inspector, harmony, motif and energy lanes, context inspector,
  notifications, AI providers, AI composer) sit in frameless scroll areas like the classic panels (MG-534), so a
  wide panel scrolls inside its dock instead of widening the window.
- **Edit page splitter** (`editSplitter`): the arrangement strip, the roll with its keyboard (`rollRow`) and the
  velocity and controller lanes share one vertical splitter. The roll never collapses; the others can be dragged
  shut. Sizes are kept per level (setting `shell/editSplitter/<level>`), a damaged saved state is ignored, and View >
  Reset layout restores the default.
- **Panel areas** (View > Panel areas): Fold left panels (Ctrl+F7), Fold right panels (Ctrl+F8), Fold bottom panels
  (Ctrl+F9) and Focus on editor (Ctrl+F11). The same command again brings back exactly the panels that were open, with
  the same ones in front. Opening a panel of a folded area from View > Panels unfolds that area. Folds are kept per
  workspace and level (setting `shell/fold/<workspace>/<level>`), next to the saved dock layout. Floating panels are
  not folded.
- **Automatic folding.** When the workspace page would fall below 960x420 logical pixels (800x360 until MG-403 applied the token theme at start, which put the shell's own minimum width above 800), the shell folds the bottom
  area while the height is short, then the right and the left area while the width is short, and says so in the status
  bar. Automatic folds come back by themselves when the window has room again; the musician's folds never do. An area
  the musician brings back after an automatic fold stays until the window has room for every area.
- None of this changes the song, its revision, the transport or a panel's content; all settings are per-user view
  preferences and never part of a song, a workspace database or an export.

#### Evidence

CTest `core.shell_responsive` (Qt-free) checks the fold text round trip (fixed example and 200 random states), refusal
of damaged text, the automatic planner against a brute-force reference on 1,000 random windows, the critical-control
table and the fold keys. CTest `test_responsive_layout`, `test_responsive_layout_150` and `test_responsive_layout_200`
run the studio2 window on the offscreen platform at toolkit scale 1, 1.5 and 2.

Result (2026-12-01): at each of the three scales, 10 workspace/level combinations at 1280x720 logical, 130 critical
controls judged, 0 inaccessible; window minimum within 1280x720; fold and unfold of each area restored the same panels
in every workspace; the song revision and the transport state did not change. Logs: `.autonomy/evidence/MG-402/`.

##### Screenshots from the real host

Window renders (`QWidget::grab`) made on the build host's Windows platform (not the offscreen platform), not
photographs of a monitor. The host screen is 1728x1084 logical at 100%. At toolkit scale 150% and 200% that screen is
only 1152x723 and 864x542 logical, so the window manager kept the window smaller than the requested 1280x720; the file
names give the actual logical size. In all nine renders the critical-control check of the live window found 0
inaccessible controls (at 200% the window's minimum height, 588, is taller than the screen's available 518).

| Scale | Compose (Simple) | Edit (Professional) | Arrange (Professional) |
|---|---|---|---|
| 100% | [1280x720](../../../../../../.autonomy/evidence/MG-402/screenshots/mg-402-compose-simple-1280x720-scale100-windows.png) | [1280x720](../../../../../../.autonomy/evidence/MG-402/screenshots/mg-402-edit-professional-1280x720-scale100-windows.png) | [1280x720](../../../../../../.autonomy/evidence/MG-402/screenshots/mg-402-arrange-professional-1280x720-scale100-windows.png) |
| 150% | [1155x710](../../../../../../.autonomy/evidence/MG-402/screenshots/mg-402-compose-simple-1155x710-scale150-windows.png) | [1155x710](../../../../../../.autonomy/evidence/MG-402/screenshots/mg-402-edit-professional-1155x710-scale150-windows.png) | [1155x710](../../../../../../.autonomy/evidence/MG-402/screenshots/mg-402-arrange-professional-1155x710-scale150-windows.png) |
| 200% | [866x555](../../../../../../.autonomy/evidence/MG-402/screenshots/mg-402-compose-simple-866x555-scale200-windows.png) | [866x588](../../../../../../.autonomy/evidence/MG-402/screenshots/mg-402-edit-professional-866x588-scale200-windows.png) | [866x588](../../../../../../.autonomy/evidence/MG-402/screenshots/mg-402-arrange-professional-866x588-scale200-windows.png) |

The renders also show that on this host (Windows in dark mode) the menu bar and header take the system's dark colours
while the canvases keep the light theme; theme consistency is MG-403.

#### Limitations

- Display scale is the toolkit scale factor; the real Windows display setting, moving the window between monitors of
  different scale and changing the scale while running are owner-pending.
- A 1280x720 window at 150% or 200% needs a screen of at least 1920x1080 or 2560x1440 pixels; the build host's screen
  is smaller, so the real-host renders at those scales are smaller windows (see above).
- The dividers of the Edit splitter are pointer controls; keyboard users get more editor room with the fold commands
  and the Simple level.

### Shell parity and default shell (MG-406)

**Decision (2026-12-01): the parity gate passed; the studio starts in the Studio 2.0 shell.** The classic studio
stays available: start it with `--shell=classic` (or `--shell classic`). `--shell=studio2` still works; an unknown
value starts the default shell and the status bar names it. Windows built in code (tests, tools) stay classic unless
they ask for Studio 2.0, so every classic test still tests the classic studio. The recorded outcome is
`shell::kStudio2IsDefault` (include/midigenesis/shell/integration.h); `test_shell_parity` fails if it disagrees with
the live comparison.

#### Evidence (automated, offscreen; not a usability study)

CTest `test_shell_parity` builds a classic and a Studio 2.0 window on the same per-user settings and compares them:

| Check | Result |
|---|---|
| Named commands of the classic menu bar found in a Studio 2.0 menu | 71 of 71 |
| Key sequences differing (defaults, plus an override saved before start) | 0 |
| Classic panels shown in Studio 2.0 (directly, or in the MG-399 merged dock and tab) | 16 of 16 |
| Theme choice, reduced motion and key overrides carried classic to Studio 2.0 and back | pass |
| Every settings key either shell wrote classified by the preference table | pass |
| Dock arrangement kept per shell (neither overwrites the other; consolidated docks never come back) | pass |
| Provider entry points from Studio 2.0 through the window's single provider factory (mock adapters; offline builds nothing) | 4 of 4 (`studio_compose_local`, `models_connection_test`, `provider_studio_check`, `composer_session`) |
| End to end on a song workspace: compose offline, edit (one undo step), Arrange, Analyze, History, undo, reopen | pass |

Summary line printed by the test: `parity: 87 objects (71 commands, 16 docks), 0 missing, 0 key differences`.
Logs: `.autonomy/evidence/MG-406/`. Startup choices: CTest `core.shell_integration` (10 command lines);
`studio.startup` (default shell) and `studio.startup_classic`.

Found and fixed by the gate: a panel requested right after the window appeared could be folded away again by the
pending MG-402 automatic fit; the area holding a requested panel is now kept open until the window has room again.

#### Intended differences after the Round 4 page redesign (MG-596)

The parity checks above are unchanged and still pass: every classic command keeps its route and keys, every classic
panel is still shown in Studio 2.0. These Studio 2.0-only changes are intended and tested (CTest `test_studio_pages`):

| Studio 2.0 change | Why | Classic shell |
|---|---|---|
| Four page tabs Create, Edit, Arrange, Review replace the five workspace tabs; Analyze and History are Review sections (Ctrl+4, Ctrl+5) | Owner decision 2026-12-02 (one Review page) | unchanged (no tabs) |
| View > Workspaces commands read Create, Edit, Arrange, Review, Review > History (same object names and keys) | the menu mirrors the page tabs | not present |
| The shell's second Transport > Return to start entry is gone; Return to start (Ctrl+Home) and the header To start button remain | one command per task (IA catalogue: retired) | unchanged |
| Panels shown per page follow the IA catalogue (page table in `src/shell/layout.cpp`); the MGL plan, Generators, Roles and AI providers open from View > Panels (mirror) and the Panels tab instead of the Compose layout | no primary task depends on the View menu; the rest are anchored | unchanged |
| Region locks, arrangement templates, AI work overlay and timeline comparison are hosted on Edit, Arrange and Review > History | built panels that no menu reached | not present |
| A top-level tab bar Studio and Panels (Ctrl+Tab, View > Studio or Panels tab); the Panels tab moves a panel there and back (MG-597) | owner request 2026-12-01 and decisions 2026-12-02 | not present |
| Quality, Evaluation, Variations and Compare open in the Review page (MG-600 hub sections) instead of their own docks, which say "Moved to Review" | one Review page (owner decision 2026-12-02) | unchanged (own docks) |
| Saved Studio 2.0 page layouts of version 399 are discarded once (version 596) | stale arrangements would hide the page panels | `window/state` untouched |

#### Preferences

One per-user settings store for both shells (no copies):

| Settings | Shared | Note |
|---|---|---|
| `keymap/` | yes | key overrides (MG-527 editor) |
| `ui/` | yes | theme choice, reduced motion, follow playhead, text scale |
| `midi/`, `export/` | yes | MIDI devices, export assistant |
| `network/`, `consent/`, `studio/` | yes | network mode and endpoints, consent, provider and model choices |
| `window/geometry` | yes | the same main window |
| `window/state` | classic only | classic dock arrangement |
| `window/studio2/state` | Studio 2.0 only | Studio 2.0 dock arrangement (beside its per-workspace layouts) |
| `shell/`, `viewSession/` | Studio 2.0 only | workspace, level, layouts, folds, splitters, undocked windows, per-song views |

Settings written by older builds keep working: a missing key means the default. Credentials are never part of these
settings, and nothing here enters a song.

#### Limits

- Reachability and key equality are checked automatically on the live windows; comfort and discoverability for people
  are not measured (no participant study in scope).
- Real-monitor and real-provider runs remain owner-pending as recorded by MG-402, MG-405 and the provider features.

### Comparison journey (MG-511): phase gate of "Musical candidate comparison and audition"

The gate for MG-497..MG-511, run on 2026-12-01 after `git merge main` brought MG-497..MG-506 onto the MG-507..MG-510
branch. Specification: specs/511-mg-511-comparison-journey/. Evidence: .autonomy/evidence/MG-511/.

#### What the journey does (test_comparison_journey_sqlite, real SQLite song file)

| Step | Feature | Check |
|---|---|---|
| Two scripted candidates of the intro bass task (labelled mock) | MG-363 | stored, transcripts disabled |
| Browse | MG-497 | two undecided rows |
| Note diff | MG-498 | one added note each |
| Metrics side by side | MG-502 | reference + two candidate columns, fingerprint |
| Listen | MG-500 | A/B switch plan lands on the same tick (logical plan check; no audio played, no listening claim) |
| Annotate, choose, save a view setting | MG-503, MG-504, MG-404 | two annotation versions, one choice, one view preference |
| Revise offline | MG-505 | child candidate of the same task; parent still verifies |
| Rank | MG-506 | three candidates ranked by the person's own choices |
| Keep as alternative | MG-507 | main unchanged, origin recorded |
| Accept part of the child | MG-508 | exact previewed version; main changes exactly once, by the person |
| Reject the other | MG-509 | music kept |
| Export the alternative | MG-510 | MIDI + WAV + manifest |
| Close, reopen, reopen read-only | MG-511 | fingerprint, browser rows, raw candidate blobs, export manifest identities identical; zero provider attempts; read-only writes refused |

`core.comparison_journey_standalone` checks the fingerprint itself (equal after reopening the service and read-only;
each planted change detected by name).

#### Divergences (recorded, not hidden)

- The MG-497..MG-506 panels (candidate browser, note diff, side-by-side roll, A/B audition, compare metrics, annotations,
  preferences, revision request, variant ranking) are still undocked: they are not yet placed in the Studio 2.0 shell with
  View commands and access keys. The journey is therefore verified at the workspace level on a real song file and by each
  panel's own offscreen test, not through one studio window.
- The MG-500 A/B audition controller is not wired to MainWindow's single transport owner, mixer and backend in this
  branch; the journey checks the A/B switch plan only.
- The MG-499 side-by-side roll and MG-501 loop region are GUI/transport features covered by their own tests and not
  repeated in the journey.
- The MG-507..MG-510 candidate decisions window is reachable from Edit > Candidate decisions... (keyboard: Alt+E, D), not
  yet from a shell workspace tab.
- No human listening, owner walkthrough or real provider revision was performed; scripted candidates are labelled mock.

### Task success harness: scripted journeys on Studio 2.0

**Label: scripted automation of the UI; not a usability result.** Nothing here was observed with people. The numbers
describe how many interactions the studio as built needs for each journey under synthetic input, how often a step
failed, and how long the scripted run took on one loaded development host. They are not human task times, success
rates, satisfaction or learnability.

Tool: `task_success_harness` (tests/tools/task_harness), checker `mg_repo_check task-success`, contract
[specs/552-mg-552-task-success-harness/contracts/task-success-report.md](../../../../../../specs/552-mg-552-task-success-harness/contracts/task-success-report.md),
[research page](../../../../../../specs/552-mg-552-task-success-harness/research.md) (S930, S931; S430, S431, S432 reused).

#### Method

Each run opens the real studio window (Studio 2.0 shell, offscreen platform) on a new song workspace folder (real
SQLite) with temporary settings, an empty credential store, no audio device and no network. Preconditions are prepared
untimed by direct calls (a stored song, extra versions, a plan). The timed part delivers QTest mouse and key events to
the real controls and answers modal dialogs inside their own event loop. Oracles read the committed workspace state,
including a second read-only reader of the workspace database. Counts follow MG-303/MG-314: clicks, key chords,
keystrokes (Shift counted), typed characters, dialogs answered, primary actions. A run is `completed`,
`completed_with_gaps` (a step whose control is not in the shell yet is recorded, never faked) or `failed`.

#### MG-552 base journeys (record `.autonomy/evidence/MG-552/task-success.json`)

Release, Qt 6.11.1, Intel Core i9-14900K (32 logical processors), 3 runs per journey. Host busy fraction before the
timed runs: 0.78 (other checkouts were building), so the times carry heavy load. Interaction counts were identical in
every run. Re-recorded after the 2026-12-01 follow-ups (Compare dock, plan lock), see "Follow-up re-recording" below.

| Journey | Steps | Primary | Clicks | Key chords | Typed chars | Dialogs | Completion rate | Step error rate | Expected refusals | Gap steps | Time ms median (min-max) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| first_song | 3 | 2 | 3 | 0 | 15 | 0 | 1.0 | 0 | 0 | 0 | 630 (626-632) |
| edit | 4 | 2 | 2 | 5 | 0 | 0 | 1.0 | 0 | 0 | 0 | 624 (623-702) |
| arrangement | 5 | 5 | 6 | 4 | 0 | 0 | 1.0 | 0 | 0 | 0 | 661 (652-685) |
| compare | 12 | 11 | 14 | 0 | 0 | 0 | 1.0 | 0 | 0 | 0 | 336 (319-377) |
| restore | 4 | 4 | 8 | 4 | 0 | 3 | 1.0 | 0 | 3 | 0 | 141 (121-172) |
| resume | 2 | 2 | 0 | 1 | 0 | 0 | 1.0 | 0 | 0 | 0 | 358 (312-366) |

Journey details: the edit journey clicks a visible note of the active track and presses Up; on this song no note of
the active track is in view after Ctrl+2, so the script first clicks the roll (a press on a context note selects
nothing) and presses X to fit the song (and would press Alt+Down to the next track while none is pressable). Restore
picks the first song version from the list; the oldest entry is the empty version the new workspace starts with.
Compare loads the fixture plan with its harmony lock (F2 fixed), generates, compares and approves a workbench proposal,
then opens View > Compare candidates, opens a stored candidate (two scripted MOCK candidates are an untimed
precondition), reads its labelled differences and hears side B of the A/B pair, which takes the studio's single
transport (oracle).

Reading: the edit time includes the 500 ms autosave pause before the oracle sees the stored version; first_song
includes offline composing. Restore counts three expected refusals over three runs (the cancelled restore list changes
nothing). The resume reopen is counted as one primary launch step without pointer input.

#### MG-553 new-user journeys (record `.autonomy/evidence/MG-553/new-user.json`)

Both journeys start from a first launch: fresh settings, no provider profiles, an empty credential store that counts
reads and writes, no audio device. Release, same host, 3 runs; busy fraction 0.19 before the timed runs (re-recorded
after the follow-ups).

| Journey | Steps | Primary | Clicks | Key chords | Typed chars | Dialogs | Completion rate | Step error rate | Expected refusals | Gap steps | Time ms median (min-max) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| new_user (default launch) | 12 | 5 | 12 | 1 | 40 | 1 | 1.0 | 0 | 0 | 0 | 262 (257-264) |
| new_user_workspace (workspace launch) | 5 | 4 | 2 | 1 | 15 | 0 | 1.0 | 0 | 0 | 0 | 449 (436-459) |

Acceptance (every run): **no credentials required** - met on both paths (0 credential writes, no credential, key or
consent dialog, no network object; the store was read 6 times for status display). **Durable workspace before
composing** - met on the workspace launch (writable workspace, a non-empty SQLite database file in the song folder
(the file name is the storage adapter's choice) and a committed initial version
before the first compose click; the song became the next committed version, confirmed by a second reader) and **met on
the default first launch** through File > New song... (MG-448 follow-up): title and description typed in the wizard,
offline composer kept, the location proposed from the per-user wizard draft (an untimed precondition holding only the
run folder, so typed counts do not depend on the temporary path), Start planning now unchecked, Create song; the
workspace was durable before the first compose click and the song became its next committed version. The earlier
default-launch path (compose into an unsaved song, then save a project file, with a cancelled-save probe) is no longer
part of this journey.

#### MG-554 professional journey (record `.autonomy/evidence/MG-554/professional.json`)

The song is the composer workbench fixture plan's three-track song, with its harmony lock (finding F2 fixed). Release,
same host, 3 runs; busy fraction 0.64 before the timed runs (re-recorded after the follow-ups).

| Journey | Steps | Primary | Clicks | Key chords | Typed chars | Dialogs | Completion rate | Step error rate | Expected refusals | Gap steps | Time ms median (min-max) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| professional | 24 | 19 | 25 | 7 | 27 | 1 | 1.0 | 0 | 3 | 0 | 1489 (1367-1491) |

Steps: Ctrl+2; click a visible note of the active track, Up; Alt+Down to the next track; click the roll and X to fit
when its notes are out of view; click a note, Up; View > Composer workbench, Regions tab, bars 2-3 typed, request typed,
Show scope, Save; View > Composer workbench again (the AI composer's tab row scrolls and the Workbench tab is out of
view), Proposals tab, Generate; View > Compare candidates, Candidates tab, open a stored (scripted MOCK) candidate,
Differences tab, A/B tab, Hear B; File > Export production MIDI into a folder.

Acceptance (every run): **all edits share one revision chain** - met: each edit is one new version on branch main
whose parent is the previous head, shown version = committed version. **No accidental inactive-track change** - met:
each edit changed exactly one note (+1 semitone) in the track that was active, nothing else. The region request was
stored (listed as saved) without a new version or a song change; the export wrote 4 MIDI files and changed neither the
song nor its versions; a second reader of the workspace saw the same song.

Generate is an **expected refusal** in every run: the manual edits detached the plan (plan state `detached`), so the
workbench disables Generate and now names the detachment and its reason (finding F3 fixed). The candidate comparison
panels are reached through the Compare dock (MG-511 follow-up); no gap remains.

#### MG-555 guided journey (record `.autonomy/evidence/MG-555/guided.json`)

A guided song session on main with the 20-bar mode fixture song and its plan. **The agent side is a scripted MOCK**
(steps with method `mock`, no interactions, no provider): it finishes the song-wide tasks and stores three bass
candidates through the product's session and candidate services; the person's side uses the real Approvals tab of the
AI composer. Release, same host, 3 runs; busy fraction 0.67 before the timed runs (re-recorded after the follow-ups).

| Journey | Steps | Primary | Clicks | Key chords | Typed chars | Dialogs | Completion rate | Step error rate | Expected refusals | Gap steps | Time ms median (min-max) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| guided | 17 | 11 | 14 | 15 | 0 | 0 | 1.0 | 0 | 3 | 0 | 965 (896-1116) |

Steps: View > Composer workbench; the Approvals tab is out of view in the AI composer's tab row, so Ctrl+Tab seven
times; select the plan, Approve; MOCK agent; Refresh; reject candidate 2; Ctrl+Q; reopen; Approvals tab again (seven
Ctrl+Tab); approve candidate 1 (the studio's song view and revision show the approved version at once: oracle, F6
fixed); candidate 3 is now listed as STALE and its approval is refused (expected refusal, F5) with the reason kept in the
status after the list refresh (oracle, F4 fixed); reject candidate 3.

Acceptance (every run): **main changes only when authorized** - met: main kept its version through plan approval, the
MOCK agent's three candidates, both rejections, the close and reopen and the refused stale approval, and advanced by
exactly one version with the person's candidate approval. **All decisions saved** - met: read from the workspace
database at the end: plan approve, candidate reject, candidate approve, candidate reject, all by the person; the two
waiting candidates and the earlier decisions survived the reopen.

#### MG-556 collaborative journey (record `.autonomy/evidence/MG-556/collaborative.json`)

A collaborative song session on draft branch `draft-1` (created from main) with the mode fixture song and plan. **The
agent side is a scripted MOCK** (method `mock`, no provider): per milestone it finishes the planned tasks and, for bass
tasks, stores a candidate and stages it on the draft through the product's collaborative staging. Release, same host,
3 runs; busy fraction 0.60 before the timed runs.

| Journey | Steps | Primary | Clicks | Key chords | Typed chars | Dialogs | Completion rate | Step error rate | Expected refusals | Gap steps | Time ms median (min-max) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| collaborative | 20 | 14 | 16 | 15 | 0 | 0 | 1.0 | 0 | 0 | 0 | 898 (784-925) |

Steps: View > Composer workbench; Approvals tab (Ctrl+Tab), approve the plan; Run policy tab, Collaborative, Suggest
stage milestones (four: Foundation, Parts, Arrangement, Review), Apply; MOCK agent finishes Foundation; Approvals tab,
Refresh, approve Foundation; MOCK agent works Parts (three bass results staged on the draft); Ctrl+Q; reopen; Approvals
tab, approve Parts. Arrangement and Review stay unapproved (partial approval).

Acceptance (every run): **draft persists** - met: the draft held its starting 2 versions plus the 3 staged results;
its head and the session's staged results read from the workspace database were identical before closing and after
reopening. **Main remains protected** - met: main's head and version count were identical at all eight checks, from the
plan approval to the approval of the second milestone after the reopen.

#### MG-557 autonomous journey (record `.autonomy/evidence/MG-557/autonomous.json`)

An autonomous song session on draft branch `draft-auto` with the mode fixture song and plan. **The agent side is a
scripted MOCK and nothing is sent**: before each simulated provider request it asks the product's autonomy admission
and, only when admitted, writes the request intent the dispatcher journals before sending; it stages bass results on the
draft. Release, same host, 3 runs; busy fraction 0.52 before the timed runs (re-recorded after the follow-ups).

| Journey | Steps | Primary | Clicks | Key chords | Typed chars | Dialogs | Completion rate | Step error rate | Expected refusals | Gap steps | Time ms median (min-max) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| autonomous | 13 | 10 | 11 | 13 | 1 | 2 | 1.0 | 0 | 0 | 0 | 441 (416-453) |

Steps: View > Composer workbench; Run policy tab (Ctrl+Tab), Autonomous, request limit 4 typed, Apply ("applies to 16
tasks when they start"); Run controls tab, Start; MOCK agent: four requests admitted (form, harmony, motif, bass s01;
one bass result staged on the draft), the fifth refused at the limit; Promote draft... in the Run controls tab,
confirmation Yes (MG-369 follow-up); Cancel, confirmation Yes; MOCK request after the cancellation refused. The session
is promoted before cancelling because a cancelled session is closed and the mode authority refuses to promote a closed
session (its draft would then be merged with Edit > Merge from branch).

Acceptance (every run): **no main overwrite** - met: main unchanged after applying the policy and the run; the
person's promotion added exactly one main version whose parent is the previous main head, with content equal to the
draft, recorded as the session's promotion decision and shown by the studio at once; main unchanged after the
cancellation. **No unapproved provider calls** - met: 0 request intents before the run, 4 (= the limit) after it,
still 4 after the cancellation; the request at the limit and the request after cancelling were refused; no provider was
configured and no network object existed.

#### Gaps (controls not reachable in the Studio 2.0 shell on this build)

None in the re-recorded runs. The three gaps of the first recording were closed by follow-ups of their owning features
(2026-12-01, docs/lab/engineering/rounds/migrations.md "Follow-up amendments"):

| Journey | Step (first recording) | Now | Owner |
|---|---|---|---|
| compare, professional | candidate_comparison_panels | View > Compare candidates opens the Compare dock (MG-497..506 panels; A/B through the single transport) | MG-511 |
| new_user | create_song_workspace | File > New song... opens the MG-448 quick-start wizard | MG-448 |
| autonomous | session_promote_control | Promote draft... in the AI composer's Run controls tab | MG-369 |

#### Summary of all journeys (scripted automation; not a usability result)

| Feature | Journey | Acceptance conditions | Result in 3/3 recorded runs |
|---|---|---|---|
| MG-552 | first_song, edit, arrangement, compare, restore, resume | journeys complete; counts stable | completed |
| MG-553 | new_user, new_user_workspace | no credentials required; durable workspace before composing | met / met on both launches |
| MG-554 | professional | all edits one revision chain; no inactive-track change | met / met |
| MG-555 | guided | main changes only when authorized; all decisions saved | met / met |
| MG-556 | collaborative | draft persists; main protected | met / met (recorded before the follow-ups; not re-recorded) |
| MG-557 | autonomous | no main overwrite; no unapproved provider calls | met / met |

#### Findings while scripting

- **F1 (fixed in MG-552): Edit workspace crash after a stored edit.** In a song workspace the document shows a pending
  edit until the autosave stores it, then shows the stored score, another object with the same content and no
  `changed()` signal. The layered roll kept pointers into the pending song and painted from freed memory: switching to
  the Edit workspace after a stored edit crashed in `TimeMap::ticksPerBar` (grid painting). `LayeredRollEditor` now
  rebinds the view when the shown song object changes on a save-state change; regression test
  `tests/gui/test_roll_commit_rebind.cpp` (fails without the fix: the view still points into the freed pending song).
  The fix is outside the planned file list; it was needed because the edit journey could not run, and it is a
  use-after-free in normal editing (any stored edit followed by a repaint of the roll).
- **F2 (fixed in the MG-328 follow-up): the composer workbench could not load a plan with a lock into a song workspace.** Loading the
  fixture plan (harmony `LOCK BAR 2`) through `ComposerWorkbench::loadPlanText` is refused with `ws.service.locked`
  ("lock changes need kind lock_change") because the change is committed as an ordinary edit. The compare journey's
  untimed precondition used the same plan without the lock. Fixed: `compilePlan` stores the compiled music
  (`mgl_compile`) and then the plan's locks as the person's lock change (`lock_change`); the journeys load the plan with
  its lock.

- **F3 (fixed in the MG-328 follow-up): after manual edits the workbench said no plan is stored.** Once roll edits detach the plan
  (plan state `detached`), the composer workbench disables Generate and shows "No plan is stored with this piece; load
  a plan to get proposals." The detachment and its reason (which the workbench reports as `workbench.plan_detached`
  when Generate is called directly) are not shown on that path, so a person is told to load a plan that the song
  still references. Fixed: the workbench says the plan is detached, gives the reason and how to compile it again;
  Generate stays unavailable (expected refusal).

- **F4 (fixed in the MG-454 follow-up): the Approvals tab hid why an approval was refused.** When a decision is refused (for example
  a candidate whose base is no longer the head of its branch), the panel writes "Not done: <reason>" and then refreshes
  the list, which replaced the status with the waiting count. Fixed: the reason stays first in the status until the
  person acts (Refresh, a decision, a comparison); the guided journey checks it.
- **F5 (observation): one approval makes the other waiting candidates of the same base stale.** The candidates touched
  disjoint bars, yet after one approval the others are refused (listed as STALE) rather than revalidated as a disjoint
  rebase; AutoCreator section 5 allows either, so this is recorded as the studio's current behaviour, not a failure.
  The person must reject (or ask for revision of) each remaining candidate; the refusal now shows its reason (F4).
  Owner: guided mode / conflict resolution (MG-365, MG-367); unchanged by the follow-ups.
- **F6 (fixed in the MG-465 follow-up): the studio's song view did not follow an approval made in the Approvals tab.** After the
  person approves a candidate, main has the new version (confirmed through the workspace service and a second reader),
  but the studio's own song view keeps showing the earlier song until the workspace is reopened: the approval commits
  through a separate document bridge and the studio document is not refreshed. A manual edit made at that moment would
  start from the earlier song (and should then be refused as stale by the compare-and-commit path; not exercised here).
  Fixed: `StudioDocument::followCommittedHead()` after every Approvals-tab decision and session promotion; the guided
  and autonomous journeys check that the studio shows the new version.

#### Follow-up re-recording (2026-12-01)

After the follow-ups the MG-552, MG-553, MG-554, MG-555 and MG-557 records were recorded again (Release, 3 runs each,
same host, the busy fractions above); MG-556 was not re-recorded (its journey did not change). Times are not comparable
with the first recording: the host load differed and several journeys gained steps. While the Release suite ran tests
in parallel, one counts-only smoke run failed once in the edit journey because the workspace open progress dialog
(MG-550, shown when opening takes longer than 500 ms) appeared under load; the serial rerun passed. This is a harness
sensitivity to host load, not a product change.

#### Limitations

- Synthetic input has no visual search, reading or decision time and skips the operating system's input queue.
- The script knows where each control is; discoverability is not measured here (see MG-314 for the classic studio).
- Times come from a shared host under load; they are comparable only with later runs of the same harness on the same
  host and load, and the load is recorded with each report.
- Offline only; no provider is configured, and no network object may exist (checked in every run).

### MG-607 real provider connect check: runbook

Owner decision 2026-12-02: a spend cap of 10 USD for MG-607, so the hard cumulative Claude cap of the real-validation
tool is **71.711733 USD** (61.711733 USD already charged in `.autonomy/evidence/real-runs-20261201/spend.jsonl` plus 10).
The cap is built into the tool (`--cap` can only lower it); every Claude request's worst case is checked against the
spend file total under a cross-process lock before it is sent, and nothing more is sent after a failure or refusal.

Update 2026-12-03 (MG-642): the owner approved another 20 USD, so the tool's hard cap is now **91.711733 USD**
(`mgrv::kHardCapUsd`); see docs/lab/engineering/rounds/round3/performance/measured-results.md. The MG-607 commands below are unchanged history.

These steps are run by the lead only, from the repository root, with a Release build of `real_validation`
(`cmake --build --preset windows-msvc-release --target real_validation`). The harness itself and its tests send no
real request: the tests use a scripted model list, a scripted adapter and a loopback mock server on a random port.

#### What the commands run

- `connect`: the studio's one-step Claude connect (key from `--key-file`, first account only; `GET /v1/models`; newest
  Opus by the provider's line, lifecycle and date; parameters derived from the model's metadata; consent recorded in a
  temporary consent store; settings in a temporary file). The key is stored under a **test-scoped** Credential Manager
  target `MidiGenesis/test/mg-607-connect-<pid>-<ms>` (never the studio's `MidiGenesis/claude-api-key`), deleted at the
  end, and the deletion is verified with a fresh read. No Messages request is sent; the model list request costs
  nothing. Then the studio's local auto-detect against `127.0.0.1:<port of --local-url>` only (embedding models are
  never offered): detected model, loaded context length and derived parameters. `--claude no` or `--local no` skips a part.
- `aisong`: one AI song end to end through the app's core path: brief (saved first) -> LLM plan through the MG-593
  song-session planner (one repair turn at most; the offline planner is never used, a plan failure is recorded as a
  failure of the real path) -> approval (generation plan check, adopt and start the guided durable session) -> generation
  through the MG-218 coordinator with the MG-611 role tool loop on (song tools plus the in-app registry tools; a loop is
  recorded durably on the session's task of the role when the session has one, otherwise in memory, as in the studio;
  the result reports `tool_loops` and `tool_loops_durable`) and the studio's budget of 32 provider calls, shared fairly between the roles, -> approval of every staged
  proposal -> the final song as one version of the temporary workspace. The provider chain is the shared MG-482 chain
  (response isolation/validation, audit, privacy, budget, consent) with the tool's wire guard around the adapter.

#### Commands (Qwen first, then Claude)

Set `E=.autonomy/evidence/MG-607` and `RV=build/windows-msvc/Release/mg_qt_tests.exe real_validation` (the real_validation program of the mg_qt_tests test runner). LM Studio must be running
with `qwen/qwen3.8-27b` loaded. Use a scratch directory outside the repository for `--work`.

1. Local detect (no Claude):
   `RV connect --out E/real-local-connect --claude no --local-url http://127.0.0.1:1234`
2. AI song with the local model:
   `RV aisong --provider local --model qwen/qwen3.8-27b --local-url http://127.0.0.1:1234 --out E/real-local-aisong --work <scratch>/aisong-local --checkpoint E/real-local-aisong/checkpoint.jsonl`
3. Claude connect (model list only, no charge):
   `RV connect --out E/real-claude-connect --local no --key-file claude-api.txt`
4. AI song with Claude (use the model selected in step 3 if it has a confirmed price in the tool's table; otherwise the
   tool refuses before sending with `real.price_unknown`):
   `RV aisong --provider claude --model claude-opus-5-5 --key-file claude-api.txt --spend-file .autonomy/evidence/real-runs-20261201/spend.jsonl --cap 71.711733 --out E/real-claude-aisong --work <scratch>/aisong-claude --checkpoint E/real-claude-aisong/checkpoint.jsonl`

Exit codes: 0 done, 2 usage, 3 refused, blocked or real path failed (see `result.json`), 4 tool error. A rerun with the
same `--checkpoint` replays saved answers and never resends a request whose outcome is unknown.

#### Evidence that lands in `.autonomy/evidence/MG-607/`

- `real-local-connect/result.json`, `real-claude-connect/result.json`: `mock: false`; Claude: selected model id, display
  name, line, date, derived parameters with their sources, masked key only, consent recorded, credential stored /
  deleted / verified absent, request and page counts; local: detect state, probed URLs, offered model, loaded context,
  derived parameters, models not offered (embedding) with the reason.
- `real-*-aisong/result.json`: `mock: false`; plan status and provenance (provider, kind, model, mock flag, attempts,
  repair turns, tokens, request digests), `real_path` ok or failed, adopted session, per-role provider calls, tool calls
  by tool name, tool loops (durable), proposals staged / approved / refused with merge decisions, tokens, charged USD,
  wall time, final version, score hash, bar / track / note counts and the symbolic metrics summary (no aesthetic
  judgement).
- `real-*-aisong/wire.jsonl`: one dispatch and one result line per request (request id, usage, stop reason, tool names,
  timing, worst case and charge; never content). Claude lines are also appended to the shared spend file.
- `real-*-aisong/checkpoint.jsonl`: saved answers for replay (model output, no credentials).

Mock runs (`--mock yes`, used only by `test_real_validation_connect`) are labelled `mock: true` with a "not a real
model result" note and never count as MG-607 evidence.

### MG-642 real song production check: runbook (lead only)

Owner decision 2026-12-03: another 20 USD of real-run spend, so the hard total Claude cap of the real_validation tool is
**91.711733 USD** (`mgrv::kHardCapUsd` in `tests/tools/real_validation.h`; `--cap` can only lower it). The committed
total at the approval was 63.453581 USD in `.autonomy/evidence/real-runs-20261201/spend.jsonl`. Stop rule (owner): stop
at 80% of the cap; never resend an uncertain request.

The implementing agent built and tested this mode with mock providers only. Nothing below has been run against a real
provider yet: the real run, its evidence and the acceptance record (spec SC-006) are the lead's remaining step.

#### What the command does

`real_validation production` takes one brief through the research song stages (docs/lab/production-strategy.md
sections 3 and 7) on the MG-633 campaign:

| stage | lane | what | required |
|---|---|---|---|
| S0 | Claude | brief to song spec (JSON), 1 repair turn | yes |
| S1 | Claude | plan with hook (MGL, MG-625 plan prompt v2; lint errors refuse), 1 repair turn | yes |
| S1.5 | offline | MG-619 plan lint report | - |
| S2 | Qwen | alternative hook (complete plan, only THEMEs changed) | optional |
| S3 | offline | compile each usable plan at seeds 1 and 2 | - |
| S4 | offline | guards (hard gate, length, collisions, stepwise, entropy, chord tones, theme recurrence) | - |
| S5a | Qwen | first critique citing the guard facts | optional |
| S5b | Claude | final critique as an MGL diff (MG-625 K6 check), 1 repair turn | optional |
| S6 | offline | apply the diff, check and compile it, rank all candidates by guards | - |
| S7a, S7b | Qwen | MG-631 judge, both orders (disagreement = tie = guard ranking) | optional |
| S8 | offline | export `song/song.mgl`, `song/song.mgproj`, `song/song.mid` | - |
| AB | Claude | album bible (MG-625 K1), only when the preflight says it fits | optional |

Every Claude request: campaign reservation (campaign budget limited to 80% of the run allowance), consent, privacy,
audit, in-memory budget and the wire guard (worst case against the shared spend ledger and the hard cap under the
cross-process lock; dispatch line before, result line after; nothing more after a failure). Qwen goes only to the
loopback LM Studio endpoint. Optional stages never fail the song. If the run stops on the budget or the brief is held
or failed, the song is finished offline from the accepted S1 plan and the summary announces it.

#### Commands

Run from the repository root with a Release build. `RV=build/windows-msvc/Release/mg_qt_tests.exe real_validation`.
LM Studio must be running on 127.0.0.1:1234 with `qwen/qwen3.8-27b` loaded. Use a scratch directory outside the
repository for `--work`, and the same `--out` and `--work` for every resume.

1. Preflight (no provider contacted, no key read, nothing created):

   ```
   RV production --dry-run yes --out .autonomy/evidence/MG-642/real-song --work <scratch>/mg642-work --spend-file .autonomy/evidence/real-runs-20261201/spend.jsonl
   ```

   Expected: `verdict: accepted`, 13 stages (album bible included), the worst-case table and the stop line.

2. The real run (the key is passed as a file path only; never paste or print it):

   ```
   RV production --out .autonomy/evidence/MG-642/real-song --work <scratch>/mg642-work --key-file <path-to-key-file> --spend-file .autonomy/evidence/real-runs-20261201/spend.jsonl --cap 91.711733 --budget 3.00
   ```

   Optional: `--brief "<text>"` (default: the P1 "Ignition" brief), `--duration 200`, `--album no`,
   `--claude-model claude-opus-5-5`, `--qwen-model qwen/qwen3.8-27b`, `--local-url http://127.0.0.1:1234`.

3. Resume after an interruption: run command 2 again unchanged. Decided stages are not sent again.

4. A held request (summary `held`, e.g. an interruption while a request was in flight) is never resent. Decide it:

   ```
   RV production --out <same> --work <same> --key-file <path-to-key-file> --spend-file <same> --resolve <request id> --choice abandon
   ```

   `--choice retry` re-sends it once and, for a dispatched Claude request, needs `--acknowledge-duplicate-charge yes`
   (the earlier request may have been charged). Then run command 2 again.

Exit codes: 0 song exported by the campaign; 3 refused by the preflight, blocked (key, price), interrupted, held,
failed or stopped on the budget (see `summary.json`); 2 usage; 4 tool error.

#### Cost bound

- Hard bound per run: the preflight's stop line, 80% of the run allowance (`--budget 3.00` gives 2.40 USD). The
  preflight refuses when the worst case of all Claude requests (each repair turn included) exceeds it or when the
  committed total plus that worst case exceeds 91.711733 USD.
- Worst case of the default run (preflight, claude-opus-5-5 prices read 2026-12-01, every repair turn at its maximum
  input and output): song 1.565030 USD (S0 0.186120, S1 0.748540, S5b 0.630370) plus album bible 0.089920 USD,
  in all 1.654950 USD, under the 2.40 USD stop line. With the committed total of 63.453581 USD the run cannot pass
  65.108531 USD, far below the hard cap.
- Expected: 4 Claude requests (S0, S1, S5b, AB) plus up to 2 repair turns. Pilot P1a measured 0.53-0.68 USD for a
  whole 21-22 request Claude AI song; the strategy estimates 0.10-0.25 USD per staged song; expect well under 1 USD.
- Qwen is local and costs nothing; its requests may take several minutes each (reasoning).

#### Evidence to commit

Under `.autonomy/evidence/MG-642/real-song/`: `preflight.json`, `summary.json` (`mock: false`), `campaign-view.json`
(reservations and per-lane totals), `stages.json` and `stages/*.json` (checked outputs and guards; no prompts, no raw
replies), `wire-claude.jsonl` and `wire-qwen.jsonl` (request and usage lines, never content), `song/song.mgl`,
`song/song.mgproj`, `song/song.mid`, `album-bible.json` when produced, and the new lines of
`.autonomy/evidence/real-runs-20261201/spend.jsonl`. Do not commit the `--work` directory. Record SC-006 only if the
summary shows the committed total after the run at or below 91.711733 USD and no held request was resent (wire logs
show one dispatch per request). Nobody has listened to the song: metrics are guards, not quality judgements.
