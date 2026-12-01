# Research notes: MG-550 Startup/resume performance

Sources: S756 (Nielsen, response-time limits; reused from MG-545) and S751 (GetSystemTimes, host load; reused from
MG-542). No new source IDs: the range allocated to this branch was used up after the ID collision noted in
async-jobs.md.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S756 Nielsen | about 1 s keeps the flow; beyond about 10 s progress feedback is needed | named open phases with a fraction, shown from 0.5 s, so slow opens always show what is happening and fast ones do not flash a dialog | busy cursor only; per-byte progress (not available for the head read) | `test_open_progress`, studio wiring |
| S751 GetSystemTimes | idle/kernel/user time over all processors | record host load with every timing | none | report metadata |

## What was built

- `ws::OpenPhase` (mg_core): lock, database, head, recovery_scan, recovery, session_start, services, done; person-facing
  text; fraction; cancellable = before session start (Recovery only at its start, before its marks are written).
- `StudioDocument::attachWorkspace(dir, title, observer)`: the observer is called before each phase and with Done; a
  cancel request during a cancellable phase returns `doc.open.cancelled`, releases the project lock and writes nothing;
  later requests are ignored (recovery marks and the session start are single committed steps).
- Studio: a progress dialog after 500 ms (window-modal, accessible name, Cancel only while cancellable) and the status
  "Opening the song workspace was cancelled; nothing was changed."
- `startup_resume_bench` (schema `mg.startup.resume.v1`) with checker, fixtures, smoke and record.

## Measured on this host (`.autonomy/evidence/MG-550/startup.json`, `startup.log`)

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

## Limits

- The phases still run on the UI thread: the dialog is repainted between phases, not during one; the longest phase is
  the head read of a large song (see the table) and the window does not process input during it.
- Archive import gets no progress or cancel in this feature; its own validation gates (MG-354) are unchanged.
- Cancellation guarantees "nothing written" for existing current-schema workspaces; creating a new workspace or a
  schema upgrade happen inside the Database phase (MG-352 safety copy for upgrades).
- In-process repetitions: file-system caches are warm after the first run (cold-start opens are slower); measured on
  one host with other agents' builds running.
