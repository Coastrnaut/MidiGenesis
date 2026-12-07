# Tasks: mg_core part 2 portable for GCC and Clang, and cross-platform note identity (MG-985)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/r7-note-identity.md, quickstart.md
**Tests**: requested by the spec (FR-006, FR-007, FR-009).

## Phase 1: Setup

- [X] T001 Confirm the branch contains the MG-984 part 1 fixes and that no part 2 source (src/generators, src/analysis, src/evolution, src/composer, include/midigenesis/{generators,analysis,evolution,composer}) differs from main; record the pin revision

## Phase 2: Foundational (pins before any part 2 edit)

- [X] T002 [US3] Write tests/core_standalone/r7_note_identity_check.cpp per contracts/r7-note-identity.md: fixed song list lofi_hiphop, pop, rnb, rock, trap under `<fixture dir>/mgl/genres`; seeds 1 and 20261203; arms default and boundary-aware; declared family; cell key `<song>/s<seed>/<arm>`; pin key `<cell>~notes|identity`; exit 0/1/2
- [X] T003 [US3] Add the planted case to tests/core_standalone/r7_note_identity_check.cpp: cell lofi_hiphop/s1/default, first note of the first track with notes, velocity +1 (-1 at 127); notes hash must differ, identity hash must match
- [X] T004 [US3] Register core.r7_note_identity in tests/core/CMakeLists.txt (mg_test_program in mg_core_tests, link mg_core, mg_apply_flags, PASS `r7_note_identity_check: OK`, TIMEOUT 600) and core.r7_linux_build_part2 (args `part2 <repo root>`, PASS `r7_linux_build_check: OK`, TIMEOUT 300)
- [X] T005 [US3] Build Windows Release (token), run with an empty pin table to capture the 40 values, paste them into tests/core_standalone/r7_note_identity_check.cpp with the pin revision, rebuild, and run core.r7_note_identity to all 40 ok
- [X] T006 [US3] Register the pins in tests/fixtures/pins-manifest.json (path tests/core_standalone/r7_note_identity_check.cpp, class determinism) and pass governance.r6_pin_manifest

## Phase 3: User Story 1 - no Windows-only or MSVC-only code (P1)

**Independent test**: core.r7_linux_build_part2 self-test passes and reports no win-header, msvc-construct, ms-crt or platform-macro finding.

- [X] T007 [US1] Run core.r7_linux_build_part2 and fix any non-header finding in part 2 by review (none expected; the allowlist stays empty)

## Phase 4: User Story 2 - every standard name has its header (P1)

**Independent test**: core.r7_linux_build_part2 reports 0 std-header findings.

- [X] T008 [US2] Add the direct standard includes the part 2 scan reports in src/{generators,analysis,evolution,composer} and include/midigenesis/{generators,analysis,evolution,composer} (added `#include` lines only)
- [X] T009 [US2] Rebuild and run core.r7_linux_build_part2 (0 findings), core.r7_note_identity (40 ok) and core.r7_linux_build_part1 (4 ok)

## Phase 5: Polish

- [ ] T010 After the final `git merge main` (G4, G5b, G7b), re-run both tests and fix new part 2 findings with include lines only; a changed Windows cell is reported to the lead, never re-pinned
- [X] T011 Show `git diff <pin revision> -- src/generators src/analysis src/evolution src/composer include/midigenesis` is added `#include` lines only (SC-004)
- [X] T012 Full Windows Release ctest through the token; report Linux build, warnings and Linux note identity as unverified until MG-993 (SC-005)

## Dependencies

T001 -> T002..T006 (pins) -> T007, T008 -> T009 -> T010 -> T011, T012. US1 and US2 share the scan program; US3's pins must exist before any part 2 edit.

## Parallel opportunities

T002/T003 (one file) and T004 (CMake) can be written together; T007 and T008 touch disjoint files only if findings differ.

## Implementation strategy

MVP is Phase 2 (pins captured on the unchanged part 2 base), since part 2 edits must not start before it. Then the scan fixes, then the post-merge rerun.

## Phase 6: Convergence

- [X] T013 Replace the functional cast `long long(g.bars[bi].num)` at src/analysis/metric_rhythm.cpp:216 with `static_cast<long long>(g.bars[bi].num)` (GCC rejects it; value identical) per Clarifications 2026-12-07 amendment, wsl-trial B2 (missing)
- [X] T014 Replace the raw CR byte inside the char literal at src/orchestration/critique_counterfactual.cpp:174 and tests/core_standalone/mgl_theme_follow_check.cpp:45 with the escape `'\r'`, and normalise the CR CR LF line ends of src/mgl/diagnostic.cpp to LF (no content change; git then treats all three as text) per Clarifications 2026-12-07 amendment, wsl-trial B3 (missing)
- [ ] T015 Fix the real GCC -Wall -Wextra warnings in mg_core part sources, value-identical: remove the unused `fmtNum` in src/analysis/metamorphic_harness.cpp; `n * m != 0` in src/analysis/ranking.cpp:161; snprintf id buffers sized for a size_t in src/analysis/critique_set.cpp, src/analysis/experiment_stats_multiverse.cpp and src/generators/discovery_lab.cpp; value-initialise `PhrasePairResult r{}` in src/generators/melody.cpp per Clarifications 2026-12-07 amendment, FR-011 (missing)
- [ ] T016 Prove Windows unchanged after T013..T015: core.r7_note_identity 40 ok with no re-pin, core.metric_* goldens and governance.r6_pin_manifest pass, and report a changed cell or pin to the lead per FR-011, SC-003 (missing)
- [ ] T017 Exploratory WSL g++ -Wall -Wextra compile of only the changed files (not a Linux claim; Linux stays unverified until MG-993) per SC-005, Clarifications 2026-12-07 (missing)
