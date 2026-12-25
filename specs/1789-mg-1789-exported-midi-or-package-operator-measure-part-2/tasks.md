# Tasks: Note-level revision compare (MG-1789)

**Input**: specs/1789-mg-1789-exported-midi-or-package-operator-measure-part-2/ (plan.md, spec.md, research.md, data-model.md, contracts/branch-diff-notes.md)

**Feature CTest regex**: `^backlog\.cap_0301\.ac02_revision_note_diff_exact$`; touched areas:
`^core\.r6_studio_branch$|^governance\.r6_cli_parity(_planted)?$|^cli\.r6_parity_golden$|^core\.workspace_version_diff_standalone$|^cli\.catalog`
plus `ctest --preset agent-ninja-product` (tests/ and CMake files change).

**Planted faults** (in the test only, fed to the verdict): `whole-bar-listing` (every note of the edited bar listed) and
`extra-note` (one unchanged note added to the list). The verdict must reject both.

## Phase 1: Setup

- [X] T001 (built, g7-build7.log; the test passed, g7-final-3.log) Create tests/cli/studio/branch/revision_note_diff_check.cpp skeleton (Qt-free, in-memory store and `studio(...)` helper as in tests/cli/studio/branch/studio_branch_core_check.cpp) with an 8-bar 4/4 fixture song committed as revision A

## Phase 2: Foundational

- [X] T002 (built, g7-build7.log; bar rows checked in backlog.cap_0301.ac02_revision_note_diff_exact, g7-final-3.log; extra bars of a longer older song on its own time map, c71e3c4fdd) Add `struct BarMatch { int bar; std::size_t fromNotes, toNotes, matched; double f1; }` and `std::vector<BarMatch> barMatches(const Composition& from, const Composition& to)` to include/midigenesis/workspace/version_diff.h and src/workspace/version_diff.cpp: bar = `to.timeMap.positionAt(start).bar + 1` for both sides; key (track id, start tick, pitch), multiset intersection; "f1 = 2*matched/(from+to), 1.0 when both 0"; rows for every bar 1..N, "N = max of the newer song's bars and the last bar holding a note"

## Phase 3: User Story 1 - Exactly the changed notes (P1)

**Independent test**: A->B (one pitch change) lists 1 entry; A->C (one added, one removed) lists 2; A->A lists 0.

- [X] T003 [US1] (backlog.cap_0301.ac02_revision_note_diff_exact passed, g7-final-3.log; `branch diff --notes` also run by cli.group7_song_commands_e2e, g7-final-2.log) src/cli/studio/studio_branch.cpp `cmdBranchDiff` (line 183): keep `diffVersions` for the counts; when `inv.params["notes"].asBool()` resolve both refs with `resolveVersionRef` and add `notes` (per `v.notes` entry: `id`, `kind` "added, removed, modified, moved", `track`, `bar`, `beat` from the shown side's time map, `fields`, `before`/`after` as {track, start, pitch, duration, velocity} or null) and `f1_rule` "notes match by track, onset tick and pitch"
- [X] T004 [US1] (built, g7-build7.log; the catalog row is read by the feature test, g7-final-3.log) Catalog row (studio_branch.cpp line 555): `notes` boolean param, optional `notes`, `bars`, `f1_rule` output properties, one `--notes` example
- [X] T005 [US1] (backlog.cap_0301.ac02_revision_note_diff_exact passed, g7-final-3.log) Add to revision_note_diff_check.cpp: revisions B (bar 3 pitch change), C (bar 5 add, bar 7 remove), D (velocity only); checks for entry counts 1, 2, 0 (self), 1 (velocity, fields [velocity]); kinds and fields; then the planted `whole-bar-listing` and `extra-note` lists must fail the same verdict function

## Phase 4: User Story 2 - Untouched bars match (P1)

**Independent test**: A->B: bars 1-2 and 4-8 f1 == 1.0, bar 3 < 1.0; A->D: all bars 1.0.

- [X] T006 [US2] (backlog.cap_0301.ac02_revision_note_diff_exact passed, g7-final-3.log) cmdBranchDiff: add `bars` from `barMatches(fromScore, toScore)` as {bar, from_notes, to_notes, matched, f1} with f1 rounded to 6 decimals (as `studio smf diff`)
- [X] T007 [US2] (backlog.cap_0301.ac02_revision_note_diff_exact passed, g7-final-3.log) Add the bar checks to revision_note_diff_check.cpp (A->B, A->C bars 5 and 7 below 1.0 and others 1.0, A->A all 1.0, A->D all 1.0), and the no-option check: the result without `--notes` has exactly today's keys and its dump equals a dump built from those keys
- [X] T008 [US2] (registered; ctest ran it, g7-final-3.log) Register in tests/core/CMakeLists.txt after core.r6_studio_branch (line 1267): `mg_test_program(mg_core_tests revision_note_diff_check cli/studio/branch/revision_note_diff_check.cpp)`, link `mg_studio_cli mg_core`, `mg_apply_flags`, `add_test(NAME backlog.cap_0301.ac02_revision_note_diff_exact COMMAND mg_core_tests revision_note_diff_check)`, PASS_REGULAR_EXPRESSION `revision_note_diff_check: OK`, TIMEOUT 300

## Phase 5: Polish

- [X] T009 [P] (parity map row present; parity-report.md regenerated, ee97214ea1, governance.r6_cli_parity and _planted passed, g7-gov.log; command-catalog.md and cli-reference.md regenerated, 7b36533c70, both catalog checks OK) tests/cli/studio/parity/parity-map.json "branch diff" (line 1182): add "resolveVersionRef(" and "barMatches(" to `calls`; regenerate tests/resources/generated/reference/cli/parity-report.md and command-catalog.md
- [x] T010 Run the feature regex, the touched-area regex and `agent-ninja-product` through the test token; add the new test to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops it (gate 4c review 2026-12-25: backlog.cap_0301.ac02_revision_note_diff_exact and every touched-area test (core.r6_studio_branch, governance.r6_cli_parity, _planted, cli.r6_parity_golden, core.workspace_version_diff_standalone, cli.catalog*) passed in gate 4c test-product.log, which is the agent-ninja-product scope; all 4780 passed)

## Dependencies

T001, T002 first; T003-T004 then T005; T006 then T007; T008 after T005 and T007; T009-T010 last.

## Parallel examples

T004 with T005; T009 with T008.

## Implementation strategy

US1 then US2 on one branch, about 2 h; no split.
