# Analysis: MG-4131 (2026-12-22)

Read: spec.md, plan.md, tasks.md, data-model.md, contracts/, constitution 3.1.0.

| ID | Category | Severity | Where | Finding | Done |
|---|---|---|---|---|---|
| E1 | Coverage | HIGH | FR-004, T003 | variants are named as a route, the first task list tested four others only | T003 `routes` now has a variant |
| E2 | Coverage | HIGH | Edge case "cannot be read", T014 | the studio's connection reports a malformed or cut-off answer as a failure and never hands it to the judge, so no record would be written | T014 writes one with the reason and no notes |
| F1 | Inconsistency | MEDIUM | FR-008, data-model `title` | the title of a revision had no part name, FR-008 asks for part and bars | title is "Revision: Guitar, bars 5-6" |
| C1 | Underspecified | MEDIUM | US3/1, contract 5 | what the text says when no notes could be read | "The reason is kept: ..., no notes could be read." |
| B1 | Ambiguity | LOW | FR-006 | "where they are known" | known for added, changed and removed notes and for doubled notes; else only the message |

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 | T002, T005, T003 |
| FR-002 | T002, T003 `standard` |
| FR-003 | T005, T003 |
| FR-004 | T005, T003 `routes`, `later` |
| FR-005 | T003 `repair` |
| FR-006 | T008 to T012, T017 |
| FR-007 | T013 to T015, T018 |
| FR-008 | T016, T017, T019 |
| FR-009 | T018, T019 |
| FR-010 | T014, T018 `store_failure` |
| FR-011 | T006, T003 `later` |
| FR-012 | T007, T003 `later` |
| FR-013 | T002, T022 |
| FR-014 | T008, T013, T018 `private` |
| SC-001 | T003, T004 |
| SC-002 | T021 |
| SC-003, SC-004 | T003 `standard` |
| SC-005 | T019 |
| SC-006 | T022 |

Constitution: no conflict. Tasks without a requirement: none (T001, T020 are records). Requirements 14 and criteria 6, tasks 22, coverage 20 of 20,
open findings 0 (critical 0).

## Converge (2026-12-22)

First pass: 5 gaps (FR-006 for a variant without a change and for a missing answer, SC-004 for every tuning, a test for the newest 20,
two fields of the data model). They became T023 to T027; both FR-006 gaps were seen to fail first. Second pass, after them:

| Item | Met by | Test (`backlog.mg_4131.*` unless named in full) |
|---|---|---|
| FR-001, SC-001, US1/1, US1/2 | src/theory/low_tuning.cpp:144 `noteRangeInSong`, src/orchestration/result_ingestion.cpp:519 | ac01_every_route, ac01_studio_tuned_notes_accepted |
| US1/3 | `noteRangeInSong` with `openedSynthBass` | ac03_opened_song |
| FR-002, SC-003, SC-004, US1/5 | low_tuning.cpp:149, the wider end of both ranges | ac02_ranges_as_before (every role and program, no tuning and all three tunings) |
| FR-003, US2/1 | result_ingestion.cpp:523 | ac02_ranges_as_before, ac05_reason_in_words, ac05_studio_refused_answer_kept |
| FR-004, US1/6 | one check for all routes, result_ingestion.cpp:519 | ac01_every_route (action, revision, variant, part of a full song), ac01_later_checks |
| FR-005, US1/4 | the same check in `checkWindowDraft` | ac04_no_repair_request |
| FR-006, US2/2 to US2/4 | src/orchestration/refused_answer.cpp `refusalReasons`, `refusalText`; contextual_actions.cpp `keepRefused` and `ctx.empty_reply`; revision_request.cpp `recordRefusedAnswer`; variants/variant_jobs.cpp `message`; src/gui/variant_generation_panel.cpp:41 | ac05_reason_in_words, ac05_refused_revision, ac05_studio_refused_revision, ac01_later_checks (doubled note) |
| FR-007, US3/1, US3/2 | contextual_actions.cpp `keepRefused` inside `judge`, before the seam goes on; revision_request.cpp:209 before the result | ac05_refused_kept, ac05_refused_revision |
| FR-008 | src/orchestration/ai_activity.cpp:280, src/gui/ai_activity_view.cpp "Refused AI answers", src/gui/context_action_dialog.cpp `storedStatusText` | ac05_studio_refused_answer_kept, ac05_refused_kept |
| FR-009, SC-005, US3/3 | nothing sends on opening; the view only reads | ac05_studio_refused_answer_kept (3 answers scripted for 2 actions, still 3 calls after a new window) |
| FR-010, US3/4 | contextual_actions.cpp `storeError` | ac05_store_failure_stops |
| FR-011, US2/5 | result_ingestion.cpp `written` | ac01_later_checks |
| FR-012, US1/7 | src/composer/album_bible_guard.cpp:94 | ac01_later_checks |
| FR-013, SC-006 | `theory::instrumentForTrack` is not changed | `core.r6_mgl_version_corpus` (26 committed plans, same MIDI bytes), `mgl.tuning_table.no_table_same_bytes` |
| FR-014, US3/6 | refused_answer.cpp `describeRefusedAnswer`, `shortName`, `kUnknownTrack` | ac05_no_model_words |
| SC-002 | planted fault 1 in tasks.md | 11 tests of this feature fail |
| US3/5, damaged record, newest 20 | refused_answer.cpp `refusedAnswers`, ai_activity.cpp:283 | ac05_old_song |
| Edge: unreadable answer, 512 changes, a sentence said once | refused_answer.cpp | ac05_refused_kept |

Not reachable by a person yet, as the spec's Assumptions say: a provider for the revision panel, variants from a provider, and a full song
written by a model. Their tests go through the panel or the service with a scripted sender.
Gaps left: 0.
