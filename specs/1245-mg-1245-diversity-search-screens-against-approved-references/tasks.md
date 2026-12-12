# Tasks: Diversity search screens against approved references (MG-1245)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/qd-reference-screen.md, quickstart.md

## Phase 1: Setup

- [X] T001 Add `references` (MG-669 screen sources, "0..64; empty = no screen") and `referencePolicy` ("flag (default) | exclude") to `CompositionSearchOptions`, and an optional `referenceScreen` to `DiversityReport` written as `reference_screen` only when set, in include/midigenesis/evolution/diversity_search.h

## Phase 2: Foundational

- [X] T002 Validate the references with the screen before the search (return its error code; no evaluation) in src/evolution/diversity_search.cpp

## Phase 3: User Story 1 - near-copies are flagged (P1)

**Independent test**: `core.screen_qd_reference`.

- [X] T003 [US1] Screen every final-set member after the search; build items (id, outcome, max_overlap, run_hit, matched labels), flagged ids, policy, threshold, run-rule version, labels; on exclude remove flagged members and recompute final-set size, descriptor mean nearest, distinct descriptors and fingerprint figures, in src/evolution/diversity_search.cpp (toJson in the same file)
- [X] T004 [US1] Add case `qd_reference` to tests/core_standalone/screen_modes_check.cpp (song as its own approved reference: at least one flagged, final set unchanged under flag; unrelated reference: none flagged; exclude: no flagged id kept and `excluded` counted; refused provenance stops before the search; reruns identical) and register it in tests/screen_modes_core.cmake

## Phase 4: User Story 2 - no references, same results (P1)

- [X] T005 [US2] In the same case, compare the report JSON and final set without references to a search with default options (no `reference_screen`), and keep tests/unit/test_diversity_search.cpp and cli.r6_studio_lab_commands unchanged and passing

## Phase 5: User Story 3 - on the command line (P2)

- [X] T006 [US3] Pass references and policy through `labcmd::qd` (defaults keep existing callers) in include/midigenesis/evolution/lab_commands.h and src/evolution/lab_commands.cpp
- [X] T007 [US3] Expose the manifest loader as `loadScreenReferences` in src/cli/studio/studio_core.h and src/cli/studio/studio_screen.cpp; add `--references`, `--reference-policy` (`studio.usage.reference_policy`, exit 2) and the catalog schema to `lab qd` in src/cli/studio/studio_lab.cpp
- [X] T008 [P] [US3] Add tests/fixtures/screen_modes/refs_qd_unrelated.json (unrelated.mgl as the only source), refs_qd_bad.json (song.mgl with provenance "scraped"), refs_qd_pop.json (the project-owned mgl/genres/pop.mgl, provenance original) and a README line
- [X] T009 [US3] Add case `qd_reference` to tests/cli/studio/screen/screen_modes.cmake (refs_qd_pop.json approving mgl/genres/pop.mgl, the searched song: identical reruns, flagged not empty; exclude: no flagged id in final_set; unrelated: none flagged; bad policy (studio.usage.params) and policy without references (studio.usage.reference_policy) exit 2; refs_background_bad-style refused provenance via refs_qd_bad.json exits 5) and the foreach list in tests/cli/CMakeLists.txt

## Phase 6: Polish

- [X] T010 Run quickstart.md steps and the existing diversity search and lab command tests (SC-003)

## Dependencies

T001 -> T002 -> T003 -> T004/T005; T006 after T003; T007 after T006; T008 parallel; T009 after T007/T008; T010 last.

## Implementation strategy

MVP is US1 (T001-T004); US2 proves nothing changed without references; US3 adds the CLI.
