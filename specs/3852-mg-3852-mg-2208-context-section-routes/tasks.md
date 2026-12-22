# Tasks: Choose the context section from the studio, the command line and an agent (MG-3852)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/context-section-routes.md, quickstart.md
**Tests**: requested by the spec (SC-001..SC-005): one test per route plus a Qt-free core check.

## Phase 1: Setup

- [X] T001 Confirm the library behaviour the routes rely on with the existing check `core.section_context` (tests/core_standalone/section_context_check.cpp), unchanged

## Phase 2: Foundational (library-side request fields, Qt-free)

- [X] T002 Add `bool contextAware = false; std::optional<int> contextSection;` to `arrange::AlternativesRequest` in include/midigenesis/arrange/part_proposals.h and pass both to the RegenSpec in src/arrange/part_proposals.cpp (unset: unchanged)
- [X] T003 [P] Add `std::optional<int> contextSection;` to `orch::NativeVariantOptions` in include/midigenesis/orchestration/variant_jobs.h and pass it to the RegenSpec in src/orchestration/variants/variant_jobs.cpp (unset: unchanged)

## Phase 3: User Story 1 - command line (P1)

**Goal**: `studio part alternatives --context --context-section N`. **Independent test**: `cli.studio.part_context_section`.

- [X] T004 [US1] Parse `--context` (boolean flag) and `--context-section` (value) into params `context` and `context_section` in src/cli/studio/studio_core.cpp; map `regen.context_section` and `regen.context_required` to exit 5 in `exitCodeFor`
- [X] T005 [US1] In src/cli/studio/studio_part.cpp: read the two params ("a whole number" else `studio.validation.part`), set the request fields, keep the two `regen.context_*` codes in `refusal()`, add `context_section` and `context_window {begin, end}` to each version row only with a section; extend kAlternativesParams/kAlternativesOutput and the summary text
- [X] T006 [US1] CLI driver tests/cli/studio/part/context_section_cli.cmake and its registration (test `cli.studio.part_context_section`) in tests/cli/CMakeLists.txt: a 3-section song; with section 1 the rows name section 1 and its window; exit 5 with each code and nothing written; without the flags the output equals the run before (hash of the JSON without the new members)

## Phase 4: User Story 2 - agent tool (P1)

**Goal**: `generator.apply` `context`, `context_section`. **Independent test**: part of `core.context_section_routes`.

- [X] T007 [US2] In src/mcp/tools/generator_tools.cpp: add the two input properties ("context": boolean; "context_section": integer, minimum 0) and the optional provenance members `context`, `context_section`, `context_window`; with `context: true` or a section run `edit::regenerateRegion` (track id, bars of the section or range, strategy, seed, contextAware, contextSection) on the base score and store it with `storeCandidate(..., "generator.apply", <arguments>)`; return library errors with their code; without them the transaction path as before

## Phase 5: Core route check (US1, US2 and the studio engine)

- [X] T008 [US1] [US2] tests/core_standalone/context_section_routes_check.cpp (test `core.context_section_routes`, registered in tests/core/CMakeLists.txt): for one song the library, `composeAlternatives`, `nativeVariantGenerator(options)` and `generator.apply` give the same notes with section 1; both codes on each; no-option results equal the old call; a locked track on the generator.apply path is refused with `regen.locked` and stores no candidate; planted fault (a request that drops the section) is told apart

## Phase 6: User Story 3 - studio (P2)

**Goal**: two controls of the variant generation panel. **Independent test**: `gui.variant_context_section`.

- [X] T009 [US3] In src/gui/variant_generation_panel.{h,cpp}: check box `variantContextArm` "Read context, one bar each side (Alt+X)" and spin box `variantContextSection` (0..999, 0 = "none") with label "Context section (Alt+T):" (panel shortcuts), accessible names and descriptions, tab order after the time limit; the offline generator is rebuilt from them before a job; disabled for a provider engine, while busy and read-only; the engine line and the generate status name the chosen section and the stored rationale of each variant names the section and window (src/orchestration/variants/variant_jobs.cpp, only with a section); a failed row shows "failed: <message> (<code>)"
- [X] T010 [US3] Offscreen slot `contextSectionControls` in tests/gui/test_variant_generation_panel.cpp and test `gui.variant_context_section` in tests/qt/CMakeLists.txt: keyboard route by Alt+X, Alt+T and Tab, accessible names, candidates equal the library's result, each code shown, defaults unchanged
- [X] T011 [US3] UX registers: resources/ux/ia-catalogue.json, tools/repo_check/data/ux/capability-map.md, coverage and parity maps and the panel reference for the two controls (`mg_repo_check ux-capability|ia-catalogue|panel-reference`)

## Phase 7: Polish

- [X] T012 Regenerate the interface index, studio action audit, CLI reference and command catalog with their tools (cmake/regen_generated.cmake parts) and name every changed golden in evidence/results.md
- [X] T013 Add rows for new tests to tests/governance/gate_core_step/core-step-dropped-tests.tsv and tests/r6/end_user_paths/honesty-reasons.json where required; run `^governance\.(interface_index|r6_test_honesty|r6_studio_action_audit)$`
- [X] T014 Write specs/3852-mg-3852-mg-2208-context-section-routes/evidence/results.md: tests, planted faults, goldens changed

## Dependencies

T002, T003 → US1 (T004-T006), US2 (T007) → T008 → US3 (T009-T011) → T012-T014. T002 and T003 are parallel.

## Implementation strategy

MVP is US1 (command line). US2 next, then the shared core check, then the studio.

## Phase 8: Convergence

- [X] T015 Rebuild midigenesis_mcp, regenerate tests/fixtures/mcp/interop/tools.catalog.txt and tests/resources/generated/mcp/tool-catalog.md with their tools (generator.apply context, context_section) and rerun the mcp. suite per T012 / SC-003 (partial)
