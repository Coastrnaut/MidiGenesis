# Converge draft (writer): MG-3378 (group-6 build agent)

Date: 2026-12-23. Commit: the group-6 branch commit that adds this file (feat/group-6-evaluation, from integ/gate-2 50da34ec22).
Outcome (writer's draft; the outside converge after the build decides): converged by reading, with one known follow-up after the build. Nothing built or run yet (no builds before the end of gate 2): every row below is met by reading only; task boxes stay open until the agent's own build and test logs exist. All tests named here carry no `history` or `full` label (gate tier).
Follow-up (shared file): tests/cli/studio/album_export/r6_studio_analyze_composite.cmake pins the sha256 of legacy
`midigenesis analyze` output (version 3), which holds the playing report; the new fields change it. After the build a
version-4 pin is added, checked by removing the MG-3378 keys to get the version-3 bytes again. Plants:
planted-3378-{pedal-in-note,arrangement-last-note,summed-field,imported-as-arrangement}.patch.

Caller chains: (1) `midigenesis analyze SONG.mid` -> src/cli/main.cpp:1063-1064 analysis::playingReport / playingReportToJson
(src/analysis/playing_report.cpp:217-218 arrangement, :244-247 per track). (2) studio window context inspector
(src/gui/context_inspector.cpp:189 shell::inspect) -> src/shell/inspector.cpp:540 hangingNotes -> durations at :364, :411, :440.

| Item | Code | Registered test |
|---|---|---|
| FR-001 note and pedal-sustained time per track | playing_report.cpp:244-247 | backlog.mg_3378.ac01_playing (tests/analysis/CMakeLists.txt:12) |
| FR-002 arrangement time once | playing_report.cpp:217-218 | same test |
| FR-003 never summed; SC-001 | separate fields, text clause | same test |
| FR-004 note.hanging imported/repaired/pedal | inspector.cpp:440 | backlog.mg_3378.ac01_hanging (tests/inspector_findings.cmake) |
| FR-005, SC-003 old fields unchanged | golden hanging_note.findings.json gains only "durations" | core.inspector_findings, analysis.playing_* |
| FR-006, FR-007 read-only, no metric | no registry row | review |
| SC-002 planted | durationDefects | backlog.mg_3378.ac01_planted |

```
PATH   command: midigenesis analyze song.mid
INPUT  a two-track MIDI song (compiled from an 8-bar MGL)
SEES   exit 0; playing.arrangement_beats and per track note_beats, pedal_sustained_beats, apart
STORED nothing
KILL   not applicable
NOT    note time never exceeds the arrangement; no field holds a sum
TEST   cli.group6_evaluation_e2e (gate tier) runs midigenesis; the window path is covered in-process by backlog.mg_3378.ac01_hanging only
```
