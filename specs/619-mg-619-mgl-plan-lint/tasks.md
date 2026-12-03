# Tasks: MGL plan lint (MG-619)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/lint.md, quickstart.md
**Tests**: required (constitution V, test-first with a red-phase log).

## Phase 1: Setup

- [X] T001 Copy the final pilot P0 plans to tests/fixtures/mgl/lint/p0/final_0{1..4}_*.mgl and the 8 songs2 plans to tests/fixtures/mgl/lint/songs2/ (lab MGL text, unchanged; provenance README in tests/fixtures/mgl/lint/README.md)
- [X] T002 [P] Reconstruct the P0 round-0/round-1 plans from the revision log in tests/fixtures/mgl/lint/p0/r0_01_ignition.mgl (BASS D1..E2, ARP C6..D7), r0_02_long_watch.mgl (KEYS gv_ghost_variation B2..E4), r1_02_long_watch.mgl (KEYS comp_broken + PAD B2..E4, no mutes), r1_04_first_light.mgl (KEYS comp_comping + STRINGS B2..E4, no mutes), labelled as reconstructions
- [X] T003 [P] Write P1a class fixtures tests/fixtures/mgl/lint/p1a/duplicate_names.mgl, too_many_tracks.mgl (16 melodic tracks without CHANNEL), no_register_leads.mgl
- [X] T004 [P] Write one positive and one negative fixture per rule in tests/fixtures/mgl/lint/rules/<rule>_{pos,neg}.mgl (11 rules, 22 files)

## Phase 2: Foundational (tests first)

- [X] T005 Write the Qt-free check tests/core_standalone/mgl_lint_check.cpp (rule fixtures pos/neg, P0 r0/r1 findings, P1a findings, zero findings on P0 finals and songs2, canonical form unchanged, determinism, JSON shape, skipped rules on invalid plans, current corpus baseline, a pilot plan linted in under 1 s per SC-006) and register core.mgl_lint in tests/CMakeLists.txt
- [X] T006 Add CLI CTest cases cli.mgl_lint_* via mg_mgl_cli in tests/CMakeLists.txt (r0_01 exit 5 with lint.range.role_gate; final_01 exit 0 errors=0 warnings=0; --json; without --lint unchanged)
- [X] T007 Run the new tests before implementation and save the failing output to .autonomy/evidence/MG-619/red-phase.log

## Phase 3: User Story 1 - CLI lint (P1) MVP

- [X] T008 [US1] Implement the core lint in include/midigenesis/mgl/lint.h and src/mgl/lint.cpp per contracts/lint.md (11 rules, probes, ordering, bound 100+1)
- [X] T009 [US1] Measure engine hold times and polyphony with probeEngine for the P0 engines and record them in specs/619-mg-619-mgl-plan-lint/research.md; fix the sustained-part threshold (kSustainedPolyphony)
- [X] T010 [US1] Add `--lint` and `--lint --json` to cmdValidate in src/cli/mgl_cli.cpp (exit: validation code, else 5 on lint errors, else 0); update the usage text
- [X] T011 [US1] Re-run cmake configure (new source files), build Release, run core.mgl_lint and cli.mgl_lint_*

## Phase 4: User Story 2 - MCP tool (P1)

- [X] T012 [US2] Add tests for mgl.lint to tests/unit/test_mcp_registry.cpp (present, read_only, mgl.read, strict schema, findings equal the core result, parse failure)
- [X] T013 [US2] Register mgl.lint in src/mcp/mgl_tools.cpp and update the header comment in include/midigenesis/mcp/tool_registry.h
- [X] T014 [US2] Regenerate docs/mcp/tool-catalog.md and the tool-list lines of tests/fixtures/mcp/interop/*.expected.jsonl; run ctest -R "^mcp\."

## Phase 5: User Story 3 - structured result (P2)

- [X] T015 [US3] Cover lintReportJson fields and formatLintFinding in tests/core_standalone/mgl_lint_check.cpp (rule, severity, line, column, path, message, hint)

## Phase 6: Polish

- [X] T016 [P] Document `mgl validate --lint` and mgl.lint in docs/mgl/README.md
- [X] T017 Build the Qt-free core release preset and run core.mgl_lint there; /W4 /WX clean
- [X] T018 Save test logs and source revision in .autonomy/evidence/MG-619/ and commit scoped on feat/mg-619-plan-lint

## Dependencies

T001-T004 → T005-T007 (red) → T008-T011 (US1) → T012-T014 (US2) → T015 → T016-T018. US2 depends on the core of US1.

## Parallel examples

T002, T003, T004 are independent fixture files; T016 docs can be written alongside T012-T014.

## Implementation strategy

MVP = US1 (core + CLI). US2 adds the MCP tool on the same core; US3 is the JSON contract already produced by the core.

## Phase 7: Convergence

- [X] T019 Measure theme bar sums and bar-line crossings in the meter in force at the first section where a track plays the theme (src/mgl/lint.cpp checkThemeBars) per Spec Edge Cases: several meters (partial)
- [X] T020 Add a bounded-output test (more than 100 findings gives 100 plus lint.too_many_findings) to tests/core_standalone/mgl_lint_check.cpp per Spec Edge Cases: very large plans (partial)
