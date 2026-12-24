# Converge draft (writer): MG-3047 (group-6 build agent)

Date: 2026-12-23. Commit: the group-6 branch commit that adds this file (feat/group-6-evaluation, from integ/gate-2 50da34ec22).
Outcome (writer's draft; the outside converge after the build decides): converged by reading (no task appended). Nothing built or run yet (no builds before the end of gate 2): every row below is met by reading only; task boxes stay open until the agent's own build and test logs exist. All tests named here carry no `history` or `full` label (gate tier).
Plants: planted-3047-{transposed-exact,half-speed-dropped,timing-exact,count-wrong}.patch.

Caller chain: `midigenesis_ws studio melody recurrence --input SONG --params {"recall": true}` -> catalog row
src/cli/studio/studio_song_measure.cpp:194 -> cmdMelodyRecurrence (:122) -> analysis::hookRecurrenceJson 3-argument form
(src/analysis/hook_recurrence.cpp:618; the 2-argument form at :604 is the old output) ; validateRecallLabels (:694).

| Item | Code | Registered test |
|---|---|---|
| FR-001 opt-in request, refusal of a non-boolean | studio_song_measure.cpp:122-126 | cli.studio_hook_recurrence (exit 2 studio.usage.params) |
| FR-002, FR-003 exact or transformed with changes; SC-001 | hook_recurrence.cpp:618 | backlog.mg_3047.ac01_exact_and_transformed_apart (tests/core/CMakeLists.txt:391) |
| FR-004 counts per theme, hook, figure | same | same test |
| FR-005, SC-003 unchanged without request | :604 | same test (withoutRecall equals plain), cli.studio_hook_recurrence |
| SC-002 planted | validateRecallLabels :694 | backlog.mg_3047.ac01_planted (:393) |

```
PATH   command: midigenesis_ws studio melody recurrence --input song.mgl --params {"recall": true} --json
INPUT  an 8-bar MGL with a four-note hook theme
SEES   exit 0; places labelled, the first "exact", recall counts adding up to the places
STORED nothing
KILL   not applicable
NOT    the call without the request has no recall label
TEST   cli.group6_evaluation_e2e and cli.studio_hook_recurrence (gate tier), run the binaries
```
