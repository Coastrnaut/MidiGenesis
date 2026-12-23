# Analysis: MG-4148 (2026-12-22)

Read: spec.md, plan.md, tasks.md, research.md, contracts/, constitution 3.1.0.

| ID | Category | Severity | Where | Finding | Done |
|---|---|---|---|---|---|
| E1 | Coverage | HIGH | AC-2 of the ledger, FR-006, FR-007 | both speak of the status line when nothing changes; a refused alternative beside one that changes had no requirement | FR-009 added, T007 extended |
| C1 | Underspecified | MEDIUM | edge case "notes outside", T006 | with notes far above the instrument the lowest and highest pitch for new notes can cross | T005 `edges` has this case; the rule keeps an octave of room |
| F1 | Inconsistency | LOW | spec, success criteria | SC-006 stood before SC-005 | order fixed |

Checked and fine: the variant job is the only other caller of a steered regeneration and uses the same function; a lead part with a program
outside the lead list has no entry of its own (`instrumentForTrack` compares role and program), so R4 holds.

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 | T003, T006 |
| FR-002 | T006 |
| FR-003 | T002 |
| FR-004 | T002 |
| FR-005 | T006, T011 |
| FR-006 | T007, T009 |
| FR-007 | T007, T009 |
| FR-008 | T003, T005 |
| FR-009 | T007 |
| SC-001, SC-002 | T003 |
| SC-003 | T002 |
| SC-004 | T011 |
| SC-005 | T008 |
| SC-006 | T002 |

Constitution: no conflict. Tasks without a requirement: T001 (registration), T010 (guide), T012 (planted faults). Requirements 9 and criteria 6,
tasks 12, coverage 15 of 15, open findings 0 (critical 0).

## Converge (2026-12-22)

Read against the code after T012. Tests are `backlog.mg_4148.*`; the planted faults are in tasks.md.

| Item | Met by | Test |
|---|---|---|
| FR-001, SC-001, SC-002, US1/1 | src/generators/edit.cpp:549 `newNoteRange`, used at :645 for the first notes and :715 for steering | ac01_playable_instruments (30 cases; clarinet from C4, where flute and clarinet meet), ac01_studio_violin_lower |
| FR-002 | edit.cpp:551 calls `theory::noteRangeInSong`, as result_ingestion.cpp does | every case above goes through the same check |
| FR-003, SC-003, US1/4 | edit.cpp:552-554, equal ranges give equal limits | ac03_lead_and_unsteered_as_before (50 lead cases, hash from before the change) |
| FR-004, SC-006 | edit.cpp:551-552 and :654 only with a steering choice | ac03_lead_and_unsteered_as_before (15 cases, hash from before the change) |
| FR-005, SC-004 | `theory::instrumentForTrack` and `roleRangeInSong` are not changed | `core.r6_mgl_version_corpus` (26 committed plans, same MIDI bytes), `mgl.tuning_table.no_table_same_bytes` |
| FR-006, SC-005, US2/1 | contextual_actions.cpp:393 `nothingText`, context_action_dialog.cpp:207 | ac02_refusal_in_words, ac02_studio_refused_says_why |
| FR-007, US2/2 | contextual_actions.cpp:397-401 | ac02_refusal_in_words |
| FR-008, US1/2 | unchanged `steered` lines of the preview | ac01_playable_edges ("not reached" at G3), ac01_playable_instruments |
| FR-009 | `ContextActionPreview::text`, reason from MG-4131 | ac02_refusal_in_words |
| US1/3 | `noteRangeInSong` has the song's tuning | ac04_tuned_guitar (below E2, not below C2) |
| Edge: no entry, drums, notes above the instrument, density or contour only | edit.cpp:552, :654, :656 | ac01_playable_edges |
| Edge: the two ranges share less than an octave | edit.cpp:554 | no test: no instrument of today's catalogue is in this case (the smallest overlap is over an octave) |
| Edge: older actions | nothing is computed again; no record changed | none needed |
| Guide | docs/guides/quickstart.md step 9 | `docs.*` in CI |

Gaps: 0. The planted faults were caught by 3, 1 and 2 tests.
