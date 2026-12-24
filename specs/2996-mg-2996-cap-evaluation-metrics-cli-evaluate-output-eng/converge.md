# Converge draft (writer): MG-2996 (group-6 build agent)

Date: 2026-12-23. Commit: the group-6 branch commit that adds this file (feat/group-6-evaluation, from integ/gate-2 50da34ec22).
Outcome (writer's draft; the outside converge after the build decides): converged by reading (no task appended; T011 lists and T012 runs open). Nothing built or run yet (no builds before
the end of gate 2); task boxes stay open until the agent's own logs exist. Tests carry no `history`/`full` label.
Deviations: the core overload takes note id -> written event (std::map<StableId, std::string>) instead of (track, note
index); the CLI join is by lane (track name), onset scaled to the song's ticks and pitch. T012's evidence/results.md is not
written (rule 9: no logs in the repository). SC-005 (under 50 ms on 200 bars) is not timed by a test yet.
Plants (patches outside the repository, C:/GIT/MidiGenesis-tmp/spec-handover/): planted-2996-{marked-counted,copies-ignored}.patch;
the in-process plants are the three of backlog.mg_2996.ac01_planted.

Caller chain: `midigenesis_ws studio analyze --input SONG.mid --all --trace SONG.json` -> row "analyze"
(src/cli/studio/studio_album_export.cpp:1609) -> cmdAnalyze (:676; --trace without --all refused first) -> traceRoots (:641:
midi_sha256 check, chart::rootEventsByMidiId src/mgl/occurrences.cpp:301, chart::positionNotes, the join) ->
analysis::leadRepetition(score, roots) (src/analysis/lead_repetition.cpp:225 -> leadRepetitionOf :181, markedCopyOf :82,
loopFilledFinding :160) -> leadRepetitionJson.

| Item | Code | Registered test |
|---|---|---|
| FR-001 marked copies break the looping run; SC-001 | lead_repetition.cpp measure (traced block), loopingFinding | backlog.mg_2996.ac01_marked_repeat_not_penalised (tests/cli/CMakeLists.txt, after cli.studio_analyze_reports) |
| FR-002, SC-004 unchanged without a trace | one-argument leadRepetition; no traced keys | ac01 (no traced field without --trace), core.lead_repetition, cli.studio_analyze_reports |
| FR-003, SC-002 distinct bars and loop_filled | measure (traced block), loopFilledFinding | backlog.mg_2996.ac03_loop_filled_flagged |
| FR-004, FR-006 advisory, no metric, offline | no registry row; reads two files | review |
| SC-003 planted outputs | lead_repetition_trace_check | backlog.mg_2996.ac01_planted (tests/core/CMakeLists.txt, after the analysis loop) |
| Refusals (contract) | cmdAnalyze, traceRoots | ac01 (without --all, another file's trace, not a sidecar) |

```
PATH   command: midigenesis midi-export song.mgchart --dialect funk --out song.mid --occurrences song.json, then
       midigenesis_ws studio analyze --input song.mid --all --trace song.json --json
INPUT  a chart whose one-bar lead pattern is placed once over 8 bars
SEES   exit 0; lead_repetition.leads[0] traced true, marked_bar_copies 7; no melody.looping finding
STORED nothing (read-only; the export writes the MIDI file and its sidecar)
KILL   not applicable
NOT    the same bar written out as 8 patterns: 1 melody.looping finding with the trace; the run without --trace: 1 finding, no traced field
TEST   backlog.mg_2996.ac01_marked_repeat_not_penalised (gate tier), runs midigenesis and midigenesis_ws
```
