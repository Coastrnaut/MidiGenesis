# Outside converge: MG-4284

- date 2026-12-24
- commit fc642405e1
- batch batch-00
- outcome gaps (1)

Entry point: `midigenesis generate --prompt TEXT --read-back [--json]` = src/cli/main.cpp:725 -> `cmdReadBack` :684 -> `ai::briefReadBack` :717
-> src/ai/brief_readback.cpp:58 -> `applyTempoWords(..., TempoWordRoute::Ranges)` :61 (src/ai/ai.cpp:782) -> text line `readBackText` :164-174
(printed main.cpp:720) or `readBackJson` (main.cpp:719). The song side: `generate --prompt` main.cpp:462 (same route). The preview has no MCP or
studio entry point (only the CLI flag).
Tests: `cli.mg4284.preview_tempo_equals_file` (tests/cli/CMakeLists.txt:843; tests/cli/brief_read_back.cmake:72-109, CASE tempo) and
`backlog.mg4284.tempo_line` (tests/core/CMakeLists.txt:1043; tests/core_standalone/brief_readback_check.cpp:126-160). Both tier_gate, Passed in gate 2.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 preview reads tempo words as a new song | main.cpp:725 -> :684 -> :717 -> brief_readback.cpp:61 (Ranges, as main.cpp:462) | cli.mg4284.preview_tempo_equals_file; tier_gate; Passed (preview tempo = first Set Tempo of the written file, 5 briefs); backlog.mg4284.tempo_line; tier_gate; Passed | `read-back tempo: N BPM (...)`; yes | no |
| FR-002 fixed-range word: word, range, preset; no band end | brief_readback.cpp:170-172 (`rangeLow/rangeHigh`, include/midigenesis/ai/brief_readback.h:29) | backlog.mg4284.tempo_line (whole line equal to `inferred from "W", the L-H BPM range, preset P`); cli test substring; Passed | `inferred from "slow", the 60-80 BPM range, preset P`; yes, exact line | no |
| FR-003 moderate word: default of the preset | brief_readback.cpp:171 (`default of`) | both tests, case "mid-tempo house"; Passed | `inferred from "mid-tempo", default of preset P`; yes | no |
| FR-004 JSON keeps schema and fields | main.cpp:719 -> `readBackJson`; range not in JSON (brief_readback.h:29) | backlog.mg4284.tempo_line: field has its five members and preset; Passed | - | no |
| FR-005 new and repeated songs unchanged | the change is only in brief_readback.cpp; song routes main.cpp:462, :810, :864 and src/evolution/lab_commands.cpp:138 untouched | the existing generate/golden and MG-1405 checks in the gate product suite (gate 2 passed); no new test | - | no |
| FR-006 every reading place listed with a verdict | n/a (doc/process only): research.md, 9 rows (main.cpp 458/806/860/845, lab_commands.cpp:138, brief_readback.cpp 60/125, two tests); matches the callers found by grep (main.cpp:462, :810, :864, lab_commands.cpp:138, brief_readback.cpp:61; line numbers moved a few lines) | n/a | - | no |
| FR-007 guide says the preview shows the song's tempo | n/a (doc only): docs/guides/engines.md:1141 "`generate --prompt TEXT --read-back` shows the same tempo as the song and names the range (MG-4284)" | n/a | the guide sentence | no |
| SC-001 5 of 5 briefs equal | as FR-001 | cli.mg4284.preview_tempo_equals_file: slow trance, fast lofi hip hop, upbeat pop song, upbeat techno, mid-tempo house; Passed | as FR-002 | no |
| SC-002 no "low end", "high end", "default of" for slow/fast/upbeat | as FR-002 | backlog.mg4284.tempo_line compares the whole line, so these words cannot appear; Passed | as FR-002 | no |
| SC-003 with the fault put back, SC-001 check fails | n/a (process): patch C:/GIT/MidiGenesis-tmp/spec-handover/planted-4284-preview-old-route.patch exists | no recorded run of the plant (T007 open; not in C:/GIT/MidiGenesis-tmp/big-gate-1223/work/plants/results.tsv) | - | yes: plant never run |
| SC-004 earlier new-song and repeat checks pass unchanged | as FR-005 | gate 2 product suite passed | - | no |
| SC-005 research rows and the guide | as FR-006, FR-007 | n/a | - | no |
| US1, US2 acceptance scenarios | as FR-001..FR-004 | both tests (also: a tempo in numbers and `--tempo` still win, brief_readback_check.cpp:145-153) | as FR-002 | no |

## Gaps

1. SC-003: the planted fault planted-4284-preview-old-route.patch was never run; no log shows that the two tests fail with it (T007 open).

The gap already has an open task (T007), so no Convergence phase was appended. Every task box T001-T009 is still unticked although both tests
passed in gate 2; ticking is not this reader's job. No gap touches money, consent, lost work or wrong notes.
