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

- [X] T009 [US3] Run core.r7_linux_build_part1 (pinned reference.mgl SMF digest) and governance.r6_mgl_grammar_fresh after the move; record results
  T009: core.r7_linux_build_part1 and governance.r6_mgl_grammar_fresh passed (r8-test1.log; grammar_fresh again in r8-test5.log).

## Phase 6: Polish

- [X] T010 Build and run the feature tests plus `^(governance|docs)\.`, the MGL and CLI corpus suites touched; record results here
  Result (2026-12-09, slot-1, build agent-ninja-release): feature and touched-area tests 61/62 (build/r8-test1.log; the one failure, cli.r8_install_tree_offline, fixed and passing in r8-test4/r8-test7); `^(governance|docs)\.` 373/380 (r8-test5.log). The 7 failures: known governance.r6_evidence_build_record, r6_spec_frozen_at_gate, temp_leak (listed, not fixed), and four caused by this group, fixed in a7f06d7c9 and 37dc93209 (r6_pin_manifest: moved-file digests classified as determinism pins; cmake_script_policy: cmake_minimum_required in cmake/MidiGenesisResources.cmake; r6_test_honesty: reasons for the four G5 drivers; r6_studio_catalog_docs: command catalog regenerated). Re-run after the fixes: 14/14 passed (r8-test7.log).
- [X] T011 Confirm no reader of the old path remains in code (git grep), and no recorded capture or run record was rewritten

## Dependencies

T001 → T002/T003 → T004; T006 → T007 → T008. US3 only verifies. Parallel: T005 with T006.
