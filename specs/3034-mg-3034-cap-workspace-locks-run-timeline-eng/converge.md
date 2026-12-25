# Converge MG-3034
Date: 2026-12-24 · Branch: feat/group-21-roles (slot-8) · Outcome: built; 4 tests green in t3.log (slot8-g21)
Ruling (lead): only Merged windows are accepted; Analysis windows are not.

| ID | Entry-point caller | Test | Gap |
|----|----|----|----|
| FR-001/002, SC-001 | `midigenesis_ws compose` -> `cli_ws/ws_cli.cpp:2474` `runTimeline(rep.windows)` -> `orchestration/run_timeline.cpp:40` | backlog.mg_3034.ac01_rejected_and_stopped_listed | - |
| FR-003, SC-002 | cascade = longest not-accepted suffix of length >= 2 | backlog.mg_3034.ac01_earliest_cascading_failure | - |
| FR-004 | JSON `run_timeline` `ws_cli.cpp:2499`, text line `ws_cli.cpp:2527`, only when entries exist | backlog.mg_3034.ac01_all_accepted_output_unchanged (runs the real binary) | - |
| FR-005 | from the report only | all three | - |
| SC-003 | four planted timelines rejected | backlog.mg_3034.ac01_planted_timeline_rejected | - |

Deviation (lead decision, reversible): an engine window that wrote nothing and asked nobody (outcome analysis, no attempt, empty patch) is not
a part of the run, as the workflow's own missing-part rule says ("nothing was planned here", full_song_workflow.cpp). Without it every offline
compose of tests/fixtures/album/01_ignition.mgl printed "timeline: 0 rejected, 27 stopped" with kind provider_error. An analysis window that
asked a provider is still listed as not accepted (ruling kept).

```
PATH   command: midigenesis_ws compose DIR [--json]
INPUT  an imported fixture song, offline, every part accepted
SEES   no "timeline:" line and no run_timeline key (output as before)
STORED nothing new (the compose's own drafts as before)
KILL   not applicable (offline; the timeline is computed from the report after the run)
NOT    a run with a rejected part and six stopped by a spend refusal: "timeline: 1 rejected, 6 stopped; cascade from foundation Piano bars 49-56 (not_sent, budget.spend_refused), 5 parts after it" (library test)
TEST   backlog.mg_3034.ac01_all_accepted_output_unchanged (real binary); the other three call the library
```
Visible text: the "timeline: ..." line is new output text; it waits for owner.
Plant: planted-3034-no-cascade.patch. Red: backlog.mg_3034.ac01_rejected_and_stopped_listed, ac01_earliest_cascading_failure and ac01_planted_timeline_rejected (C:/GIT/MidiGenesis-tmp/slot8-g21/plants/red-A-ctest.log). The planted row crashed there (SegFault: it changed the real cascade without checking it exists); e0a4cf0049 makes it fail cleanly, 'the real timeline has a cascade and at least 3 entries' (C:/GIT/MidiGenesis-tmp/slot8-g21/plants/red-3034-ctest.log). Green after revert: C:/GIT/MidiGenesis-tmp/slot8-g21/plants/green-ctest.log (before e0a4cf0049); and with it, 4 of 4: C:/GIT/MidiGenesis-tmp/slot8-g21/plants/green-3034-ctest.log.
