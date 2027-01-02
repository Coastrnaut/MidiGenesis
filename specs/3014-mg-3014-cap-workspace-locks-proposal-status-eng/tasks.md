# Tasks: Proposal decision and change kind shown apart (MG-3014)

**Input**: specs/3014-mg-3014-cap-workspace-locks-proposal-status-eng/ (spec.md, plan.md, research.md, data-model.md, contracts/proposal-change.md, quickstart.md)

**Tests**: required by the spec (SC-001..SC-003 name them). Feature test regex: `^backlog\.mg_3014\.`

**Splits**: the studio window labels are MG-5378; no task here touches src/gui.

## Phase 1: Setup

- [x] T001 (read: reads-night-2.md section 28, bd407b324b) Read include/midigenesis/workspace/version_diff.h, src/cli/studio/studio_proposals.cpp and src/cli/studio/studio_proposal_records.h; note that `state` is the decision and must keep its meaning (FR-001, FR-006)

## Phase 2: Foundational (blocking)

- [x] T002 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg_3014.ac01_decision_and_change_apart, 1af310c7ef; read: reads-night-2.md section 28) Create include/midigenesis/workspace/proposal_change.h per contracts/proposal-change.md: `enum class ProposalChangeKind { Notes, Sound, Both, Other, Nothing, Unknown }`, `proposalChangeKindName`, `struct ProposalChange { kind; base; notes; soundTracks (track id + sorted fields); other (sorted names); reason }`, `classifyChange(const VersionDiff&)`, `proposalChange(WorkspaceService&, base, candidate)`, `proposalChangeJson`; Qt-free, no network
- [x] T003 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg_3014.ac01_decision_and_change_apart, 1af310c7ef; read: reads-night-2.md section 28) Implement src/workspace/proposal_change.cpp: sound fields exactly "channel, controls, muted, program, solo"; other categories "chords, constraints, locks, plan, renumbered_notes, sections, song, source_route, track_groups, track_names, tracks, unnamed, written_by" when they apply (`name` and `role`: track_names; `engine`: written_by; `group`: track_groups; `source`: source_route; a field that this list does not know: unnamed); `song_fields` from the comparison; rules of data-model.md; tracks ascending by id, names ascending
- [x] T004 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg_3014.ac01_decision_and_change_apart, 1af310c7ef; read: reads-night-2.md section 28) In `proposalChange`, resolve each side with `resolveVersionRef`; base = the record's base revision, else `revisionMetadata(candidate).baseRevision`; no base -> Unknown with reason "no base version"; a read error -> Unknown with reason "candidate unreadable: <code>" or "base unreadable: <code>"; never fails, stores nothing
- [x] T005 Re-run `cmake --preset windows-msvc-ninja` in the slot so the new source is globbed into mg_core

## Phase 3: User Story 1 - decision and change kind apart (P1)

**Goal**: every proposal shows its decision and its change kind as separate fields. **Independent test**: `backlog.mg_3014.ac01_decision_and_change_apart`, `backlog.mg_3014.ac02_planted_collapse_rejected`.

- [x] T006 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg_3014.ac01_decision_and_change_apart, 1af310c7ef; read: reads-night-2.md section 28) [US1] In src/cli/studio/studio_proposals.cpp, cmdProposalsList and cmdProposalsShow add `change` = `proposalChangeJson(proposalChange(service, record.baseRevision, record.id))` to each proposal object; every existing field, the `--state` filter (applied before computing), exit codes and error codes unchanged; `reason` present only for unknown
- [x] T007 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg_3014.ac01_decision_and_change_apart, 1af310c7ef; the log of 05:47 ran with the route case corrected in 6c52c06c57 at 05:04; read: reads-night-2.md section 28) [P] [US1] Create tests/cli/studio/reports/proposal_change_check.cpp mode `pairs`: an in-memory workspace with planted proposals (staged+notes, staged+sound program swap, accepted+both, rejected+nothing, staged+other chord-only, rename-only, a missing base; C2 E2 G2 C3 to C2 E2 A2 C3 under a new generator name = notes, the same notes under a new name = other written_by; group, source route, new note numbers, tempo 120 to 60, a stored detail that the comparison does not list = other, each by name; a damaged candidate and a record without any base = unknown with their own reasons); assert every (state, change.kind) pair and counts, and that the accepted proposal names its `accepted_revision` (FR-004); print `proposal_change_check: OK pairs`
- [x] T008 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg_3014.ac02_planted_collapse_rejected, 1af310c7ef; read: reads-night-2.md section 28) [US1] In the same program, mode `apart`: one program swap proposed three times (staged, accepted, rejected): the `change` objects are byte-identical, and stay so after a later version of main; print `proposal_change_check: OK apart`
- [x] T009 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg_3014.ac01_decision_and_change_apart, 1af310c7ef; read: reads-night-2.md section 28) [US1] Register in tests/cli/studio/reports/reports.cmake: `mg_reports_program(proposal_change_check)`, `mg_reports_test(backlog.mg_3014.ac01_decision_and_change_apart proposal_change_check pairs)`, `mg_reports_test(backlog.mg_3014.ac02_planted_collapse_rejected proposal_change_check apart)`; add MG-3014 to the file's header comment

## Phase 4: User Story 2 - same answer on every surface (P2)

**Goal**: `list`, `show` and the core report agree. **Independent test**: `backlog.mg_3014.ac03_surfaces_agree`.

- [x] T010 [US2] Mode `surfaces` in tests/cli/studio/reports/proposal_change_check.cpp: run `studio proposals list` and `show <id>` in process on the planted song; the `state` and `change` fields of each proposal are byte-identical between the two and equal the values worked out by hand in the test, with the whole reason text; version and event counts before and after are equal (SC-004); a record written before the feature (no `change`) keeps every old field byte-identical; print `proposal_change_check: OK surfaces`
- [x] T011 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg_3014.ac03_surfaces_agree, 1af310c7ef; read: reads-night-2.md section 28) [US2] Register `mg_reports_test(backlog.mg_3014.ac03_surfaces_agree proposal_change_check surfaces)` in tests/cli/studio/reports/reports.cmake

## Phase 5: Polish

- [x] T012 Add rows for the three new tests to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the gate's core filter drops them (kept sorted; `<name>\tsame test, same sources, runs in test-release\tyes`)
- [x] T013 Regenerate and check the interface index (tests/governance/interface_index/interface_index.cmake, MODE=write then MODE=check, "0 defects") in case the `studio proposals` output fields are indexed
- [x] T014 Build `mg_core_tests` through the build token and run `ctest -R "^backlog\.mg_3014\."` plus the studio CLI suite and `^governance\.(interface_index|r6_test_honesty)$`
- [x] T015 Planted faults, each to be seen red: `engine` counted as sound (red: pairs); source route or renumbered notes unnamed (red: pairs); a damaged candidate read as nothing (red: pairs); the candidate compared with today's main, or the decision merged into the change (red: apart) Seen so far (closeout/logs-group-2/README.md, section 2): ac01 and ac03 were red with a real older version. ac02 was red only because the older command gives no `change` field; that shows a missing way in, not that a wrong answer is caught (Decision 494, 2026-12-31: not a risk area; no further planted run is claimed here, the ordinary tests `backlog.mg_3014.*` are enough.)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> (T007, T008) -> T009 -> T010 -> T011 -> T012..T014. US2 depends on US1's command change (T006).

## Parallel opportunities

T007 can be written while T006 is in progress (different files).

## Implementation strategy

MVP: Phase 1-3 (US1). Then US2 and polish.
