# Analysis: MG-4064 (2026-12-22, slot 5)

Read spec.md, plan.md, tasks.md, research.md, data-model.md, contracts/abc-clef-header-size.md, the constitution, and for
the faults src/mgl/abc_reader.cpp:374-389 (voice(): a bare `treble-8` fails isLayoutWord and is only counted as "voice
setting(s)" at :385; `clef=treble-8` is refused at :380-383), abc_reader.cpp:22-23 and metre() (kFinePerWhole =
4 x 480 x 63 is a multiple of 3, so `M:4/3` passes the reader and is refused later by the plan's check, which today has no
place: note_import.cpp:113-114 adds the head diagnostics unchanged), and src/cli/mgl_cli.cpp:1066-1073 (cmdImport reads the
text through readInput, up to kMaxInputBytes, before importSong's 1 MiB check at note_import.cpp:299).

## Findings

| ID | Category | Severity | Location | Summary | Recommendation |
|---|---|---|---|---|---|
| F1 | Format | LOW | tasks.md T004b, T005a | task ids out of sequence | renumber T001-T010 in execution order |
| C1 | Coverage | LOW | spec US2/2 | no case for a `Q:` or `K:` value refused by the plan's check | add a note-list `"tempo": 0` case (refused by the plan, place "/tempo") to the core case |
| C2 | Coverage | LOW | spec US3/2 | the 1 MiB boundary has no case | add a file of exactly 1048576 bytes: passes the size check (it may still be refused as ABC, but not by size) |

No CRITICAL, HIGH or MEDIUM finding. No constitution conflict (mg_core change only in src/mgl, Qt-free; offline; tests
use written tunes).

## Coverage

| Item | Task(s) | Notes |
|---|---|---|
| FR-001 octave word refused, both spellings, line named | T002, T003 (a), T007 | |
| FR-002 plain clefs and layout words import | T002 (unchanged), T003 (b), T007 | |
| FR-003 header places ABC and note list | T004, T005 (d) (e) (e2), T007 | C1 |
| FR-004 size before read, exit 4 | T006, T007 | C2 |
| FR-005 accepted imports unchanged | T001, T003 (b), T010 (cli.mgl_import, core test rerun) | |
| FR-006 user reference | T009 | |
| FR-007 offline, user's way, planted fault | T003 (c), T005 (f), T007, T010 | |
| SC-001 5 of 5 octave spellings refused | T003 (a) | |
| SC-002 2 of 2 plain clefs same plan | T003 (b) | |
| SC-003 2 of 2 header places | T005 (d) (e), T007 | |
| SC-004 2 MiB refused by size; 1 MiB passes | T006, T007 | C2 |
| SC-005 planted fault refused | T003 (c), T007, T010 | |
| US1/1-4 | T003, T007 | |
| US2/1, US2/3 | T005, T007 | |
| US2/2 | T005 (e2) | C1 |
| US3/1-2 | T007 | C2 |
| Edge cases (case, K: words, layout words, JSON above limit, unreadable file) | T003 (a), T002, T006 | the JSON-above-limit and unreadable cases follow from T006 checking before the format is read; no own case (LOW, accepted) |

Metrics: 7 FR, 5 SC, 9 acceptance scenarios; 10 tasks; coverage 100%; 0 critical, 0 high, 3 low. F1, C1 and C2 are folded
into tasks.md in this commit (numbering and case lists; no FR or SC change).
