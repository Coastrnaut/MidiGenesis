# Tasks: Licence register primary sources (MG-1738)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/distribution-problems.md, quickstart.md

## Phase 1: Setup

- [X] T001 Confirm `governance.distribution` passes on the slot build before any edit (baseline) in build/windows-msvc-ninja

## Phase 2: User Story 1 - each FluidSynth and SoundFont claim names its primary licence source (P1)

**Goal**: the rule plus live sources. **Independent test**: backlog.cap_0271.ac02_licence_register_primary_sources.

- [X] T002 [US1] In checkRegister, for each claim whose `dependencies` contains exactly "FluidSynth" or "SoundFonts": require a non-empty `licence_sources`; per source require `kind` in {project-licence-file, project-licence-page, upstream-author-statement} (`third-party-summary` refused by name, others "unknown licence source kind"), non-empty `origin` and `file`, `sha256` "64 lowercase hex characters"; require at least one primary source; problem texts as in contracts/distribution-problems.md; header comment names MG-1738, in tools/repo_check/checks/distribution.cpp
- [X] T003 [US1] Add `licence_sources` to DC-07 (project-licence-file, FluidSynth/fluidsynth tag v2.6.3, LICENSE, 20e50fe7aae3e56378ebf0417d9de904f55a0e61e4df315333e632a4d3555d95) and DC-08 (upstream-author-statement, fluid-soundfont by Frank Wen as carried in Debian fluid-soundfont-gm 3.1-5.3, README, 2f92d462684629f207e43815115b79d7f1ce130d30ca8792b7d82b398a8306f9) in docs/lab/engineering/licenses-review/distribution-claims.json
- [X] T004 [US1] Add four planted registerCase cases (summary source, no sources, bad sha256, unknown kind) on the SoundFonts claim in cases() of tools/repo_check/checks/distribution.cpp
- [X] T005 [US1] Register `backlog.cap_0271.ac02_licence_register_primary_sources` (mg_add_repo_check CHECK distribution ARGS --self-test, PASS_REGULAR_EXPRESSION "distribution self-test: OK") in tests/repo_check/batches/r6-281.cmake
- [X] T006 [US1] Add its sorted row "same test, same sources, runs in test-release / yes" to tests/governance/gate_core_step/core-step-dropped-tests.tsv (repo_check tests are registered in the core build too)

## Phase 3: User Story 2 - the human-readable register agrees (P2)

- [X] T007 [P] [US2] Update rows 11 and 15 (and the MG-294 section note) to name the primary sources with SHA-256 and label the Debian copyright file secondary, in docs/lab/engineering/licenses-review/review-register.md

## Phase 4: Polish

- [X] T008 Build mg_repo_check and run governance.distribution, backlog.cap_0271.ac02_licence_register_primary_sources, governance.r6_repo_check_helpers and shards, governance.gate_core_step_dropped_list, governance.interface_index, governance.r6_test_honesty

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T008; T007 any time before T008.

## Implementation Strategy

US1 is the acceptance; US2 keeps the prose register consistent.
