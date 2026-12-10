---
description: "Task list for MG-1019 MGL diagnostics registry moved to resources/mgl"
---

# Tasks: MGL diagnostics registry moved to resources/mgl (MG-1019)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/corpus-registry.md
**Tests**: requested (SC-001..004).

## Phase 1: Setup

- [X] T001 `git mv docs/mgl/grammar/diagnostics.json resources/mgl/diagnostics.json`; move the `.gitattributes` rule (`text eol=lf`) to the new path; record the pre-move Git blob SHA-256 in the manifest row and the fresh check

## Phase 2: Foundational

- [X] T002 cmake/MidiGenesisResources.cmake: kind `mgl.diagnostics` and mode `data` ("listed and digest-checked at configure, neither embedded nor installed"); update the module header rules
- [X] T003 resources/MANIFEST.json: row `{"id": "mgl.diagnostics", "kind": "mgl.diagnostics", "path": "resources/mgl/diagnostics.json", "schema_version": 1, "consumer": "mg_core_tests", "mode": "data"}` with its LF digest

## Phase 3: User Story 1 - registry lives in resources (P1)

- [X] T004 [US1] tests/r6/mgl/diagnostics/fresh_check.cpp: path `resources/mgl/diagnostics.json`; read resources/MANIFEST.json and fail `stale manifest digest for mgl.diagnostics: <want> != <got>` when the row's sha256 differs from SHA-256 of the generated text; planted stale-digest case; `--write` prints `sha256 <hex>`
- [X] T005 [P] [US1] tests/r6/mgl/cli/mgl_diagnostics.cmake path; comments in include/midigenesis/mgl/diagnostic_registry.h and tests/core/CMakeLists.txt

## Phase 4: User Story 2 - taxonomy default and refusal (P1)

- [X] T006 [US2] include/midigenesis/analysis/corpus.h `kRegistryFile = "resources/mgl/diagnostics.json"`; src/cli/studio_corpus.cpp schema description; scripts/experiments/corpus.py `REGISTRY_FILE`
- [X] T007 [US2] src/analysis/corpus_taxonomy.cpp: refuse with `corpus.registry` `<file>: not valid JSON`, `<file>: no codes array`, `<file>: codes[<i>] has no string code` (i 1-based) before use
- [X] T008 [US2] tests/r7/corpus/registry_refusal.cmake (copies tests/fixtures/r7/corpus/planted to WORK, `--p1 none`, never names the source list): 3 planted registries refused with exit 5, `studio.validation.corpus.registry` and the message; the canonical registry placed at WORK/<root>/resources/mgl/diagnostics.json accepted with no `--registry`; register `cli.r8_corpus_registry_refusal` in tests/cli/CMakeLists.txt

## Phase 5: User Story 3 - compile unchanged (P2)

- [ ] T009 [US3] Run core.r7_linux_build_part1 (pinned reference.mgl SMF digest) and governance.r6_mgl_grammar_fresh after the move; record results

## Phase 6: Polish

- [ ] T010 Build and run the feature tests plus `^(governance|docs)\.`, the MGL and CLI corpus suites touched; record results here
- [X] T011 Confirm no reader of the old path remains in code (git grep), and no recorded capture or run record was rewritten

## Dependencies

T001 → T002/T003 → T004; T006 → T007 → T008. US3 only verifies. Parallel: T005 with T006.
