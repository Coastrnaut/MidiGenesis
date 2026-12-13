# Round 3: recorded measurements

What the round 3 features measured, on which computer, and with which limits. One section per feature; the text is the
text of the feature's former source note (commit c2a3c917b, folder `../research/`), only heading levels and link paths are changed.
The numbers are records of the named runs, not promises: most runs shared the computer with other work. Source numbers (S...)
are entries of `tools/repo_check/data/research/register/sources.jsonl`. The performance gate's own records are in
[gate.md](gate.md) and [its source note](../research/performance-gate.md).

The first part holds eight complete pages, the second part shorter observed results.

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

