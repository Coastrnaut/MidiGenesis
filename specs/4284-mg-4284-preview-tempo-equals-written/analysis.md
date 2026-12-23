# Analysis and convergence: MG-4284 (2026-12-23)

**Analyze**: 7 of 7 FR and 3 of 3 SC have a task; no conflict with the constitution. One low finding: FR-005 (songs do not change) has no test of
its own; the old tests of the tempo words cover it.

**Converge**: the state of the code, read (line numbers as on 4c41c8219a, before the merge of acc3e44409). Nothing was compiled. The new command test was run once against an older program, where it fails as it
must (4 of 5 briefs, log `C:/GIT/MidiGenesis-tmp/mg4284-logs/red-4284-old-program.log`).

| Item | Where | Test |
|------|-------|------|
| FR-001 | `src/ai/brief_readback.cpp:60` | `cli.mg4284.preview_tempo_equals_file` |
| FR-002 | `src/ai/brief_readback.cpp:73`, :166 | `backlog.mg4284.tempo_line`, `cli.mg4284.preview_tempo_equals_file` |
| FR-003 | `src/ai/brief_readback.cpp:166` | the same two, "mid-tempo" |
| FR-004 | the JSON part of `src/ai/brief_readback.cpp` is unchanged | `backlog.mg4284.tempo_line` (five members) |
| FR-005 | only the preview's file changed | `core.brief.tempo_words*` (old) |
| FR-006 | [research.md](research.md), list of callers | read |
| FR-007 | `docs/guides/engines.md`, the passage on tempo words | read |
| SC-001 | as FR-001 | `cli.mg4284.preview_tempo_equals_file`, 5 briefs |
| SC-002 | as FR-002 | `backlog.mg4284.tempo_line` compares the whole line |
| SC-003 | `planted-4284-preview-old-route.patch` applies | open: not built |
| Story 1, 1 to 4 | as FR-001 | `cli.mg4284.preview_tempo_equals_file` |
| Story 2, 1 to 3 | as FR-002, FR-003, FR-004 | `backlog.mg4284.tempo_line` |

**Gap**: no build and no green run yet. T001 to T009 stay open until a log shows them.
