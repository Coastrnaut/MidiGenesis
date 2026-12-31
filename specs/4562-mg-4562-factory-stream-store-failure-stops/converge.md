# Converge (first look, the builder's own): MG-4562

Date 2026-12-24. Commit: feat/t1-parts-b 755f93ebdc (built and run in slot-4; Windows, Release, Ninja). Outcome: every FR and SC has code and a
passing test; each planted fault (C:/GIT/MidiGenesis-tmp/spec-handover/planted-4562-*.patch) turns its test red
(spec-handover/4562-plants-run-2026-12-24/). The fake Claude Code program only; no model, no network.

| Item | Entry point | Test (exact ctest name) | State |
|---|---|---|---|
| FR-001 | src/ai/factory/factory_run.cpp:1302 (`stopUnsavedNow`, called :1314 after the stream store) | `core.factory_run`, `cli.factory_unsaved_two_jobs` | passes; red with planted-4562-late-stop |
| FR-002 | factory_run.cpp:1302 (the stop is set under the lock before the after-send reading); since the join with MG-5223 the gate's second look and the last look see it | `core.factory_run` (jobs 2, held reading: 2 sends, no cells/003/attempt-1), `cli.factory_unsaved_two_jobs` (no start after the stop) | passes; red with late-stop |
| FR-003 | unchanged (the going send ends and is stored) | `core.factory_run` (cell 2 replied), `cli.factory_unsaved_two_jobs` | passes |
| FR-004 | factory_run.cpp:1306 (`reply_unsaved` event in the same locked block) | `core.factory_run` (event before the reading ends and before the end line) | passes; red with planted-4562-event-after-read |
| FR-005 | factory_run.cpp:1649 (`unsavedOwn`), :1702 (only weekly, credit, login replace the early code) | `core.factory_run` (weekly, credit, login keep their code; session limit and model limit leave reply_unsaved; another job's weekly stop kept) | passes; red with planted-4562-weekly-hidden |
| FR-006 | as FR-004 (one more events.log line) | `core.factory_run` (the MG-3930 one-job cases) | passes |
| FR-007 | factory_run.cpp:1609 (second call after reply.txt and the reply files) | `core.factory_run` (reply.txt blocked; held cell settled) | passes; red with planted-4562-stream-only |
| SC-001 | as FR-002 | `core.factory_run` (the exact count), `cli.factory_unsaved_two_jobs` (no start after the stop) | passes |
| SC-002 | as FR-004 | `core.factory_run` | passes |
| SC-003 | as FR-006 | `core.factory_run` | passes |

Promise text (A8): docs/cli/README.md:1172, "The run stops before the next send with `factory.reply_unsaved` and exit code 5", is now also held by
`cli.factory_unsaved_two_jobs` (no page text changed).

User path (spec B13.6), as built:
```
PATH      midigenesis_ws factory run --arm ARM.json --pool POOL.json --run DIR --auto-usage --jobs 2 --fake-claude (fake program)
INPUT     4 cells; a folder in the way of cell 1's stream.jsonl; the fake usage report answers read 3 (cell 1's after-send read) after 5 s
SEES      exit 5; "stream.jsonl could not be stored; its text is in the attempt's record.json; the run stops"
STORED    cell 1 held, factory.reply_unsaved, unsaved stream.jsonl, budget settled; no cells/003/attempt-1; reply_unsaved event 1.5 s after read 3 began
KILL      killed after the stop and run again: cell 1 is not resent; cells 3 and 4 are each sent once (the folder in the way stays)
NOT       without the folder: 4 sends
TEST      cli.factory_unsaved_two_jobs
```
Reading noted: the spec's KILL line says "cell 3 not started until the folder takes files"; the test leaves the folder in place for the second run
(corrected 2026-12-25; this note first said that it was removed) and checks that cell 1 is never resent and cells 3 and 4 are sent once. The spec's KILL
line was corrected the same day: a cell whose record is held or uncertain is shown, never resent. Plan.md was corrected by the writer meanwhile (only weekly, credit and login
replace the early code); the code follows it. Not tested: a stop during the store of reply-N.txt beyond reply.txt (same call path, FR-007).

## Outside readings

The table above is the builder's own look. Two outside readings (readers who did not build this feature; read only, nothing built, run or ticked)
followed it. Their findings, copied without a result of the recorder's own:

| Reading | When, read at | Verdict | What stayed open |
|---|---|---|---|
| judge-5223-join.md (the join reading of MG-5223 and MG-4562) | 2026-12-27, feat/mg-5223-join-4562 at 651a69266c (base 609765cd20); run evidence the coordinator's join log, 82 of 82 passed | code and tests converged, no money gap; MG-4562's spec not converged because of one stale SC-001 text (B1: the CLI test no longer proves "2 sends in all, cell 3 never started"; the exact count is proven by core.factory_run) | B1 (wording); T011-T014, the plant runs |
| closeout/judge-4562-last-song.md (a run whose last song is stopped during the program check) | 2026-12-27, acc7186705 (test) and 2812ba1a48 (code) | met for STOP, PAUSE, withdrawn consent, another runner and the limits; no uncertain song is hidden | 1. Rare gap: if the reason is gone again between the last look and the run's end, the run ends with factory.uncertain, exit 3 (nothing sent or lost, only the reason wrong). 2. No last-song test for consent and another runner. Suggestion, not a fault: the number of uncertain songs in the last line of a stopped run |

Later: closeout/judge-faults-34a.md (69ac74aed6) and closeout/judge-faults-18.md (bbeace9d79) read the plant runs behind T011-T014. judge-faults-34a.md
also notes 4562-no-stop-coming and 4562-no-model-look are red but no task names them.

Recorder's note (not part of the outside readings): B1 was already repaired by 0a5b8c36ec: spec.md:177 (SC-001) and spec.md:167 (the table row) name core.factory_run for the exact count.
