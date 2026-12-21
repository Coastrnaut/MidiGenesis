# Tasks: The served MGL guide shows only lint-clean examples (MG-3809)

**Input**: design documents in `specs/3809-mg-3809-served-mgl-guide-lint-clean/`

## Phase 1: Setup

- [x] T001 Register `mgl.served_guide_examples_lint_clean` in tests/mgl/CMakeLists.txt with the file of the fixture `cli.mgl_examples_out`; add its row to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core step drops it

## Phase 2: User Story 1 - The examples people and MCP clients copy are clean (P1)

**Goal**: both surfaces serve the corrected reference. **Independent test**: `mgl.served_guide_examples_lint_clean`.

- [x] T002 [US1] Write tests/mgl/served_guide_examples_check.cpp: read the command's file, the MCP guide resource and the text embedded in the prompt `learn_mgl`; all three are equal (line endings aside), hold at least 8 examples, and every example has 0 errors, 0 warnings and no skipped rule; the guide's description names the SHA-256 of the served text; a planted older reference, a text without examples and an example that does not parse are each reported (FR-001 to FR-003, FR-006)
- [x] T003 [US1] Serve the corrected reference in src/cli/mgl_cli.cpp and src/mcp/resources.cpp (text and SHA-256 in the description) and correct the comments in include/midigenesis/mgl/examples.h
- [x] T004 [US1] Regenerate tests/resources/generated/reference/mgl/model-reference.md with the command; read the served hash for `@MODEL_REF_SHA@` in tests/cmake/mcp_stdio_test.cmake and in the planted headers of tests/repo_check/r6-284/mcp_structural_driver.cmake and update_goldens_driver.cmake (FR-005)
- [x] T005 [US1] Expect the served text in tests/core_standalone/mcp_check.cpp, tests/unit/test_mcp_resources.cpp and tests/r6/mgl_parity/reference_check.cpp

## Phase 3: User Story 2 - Old planner requests stay reproducible (P1)

**Goal**: no prompt byte changes. **Independent test**: the prompt hash suites, unedited.

- [x] T006 [US2] In tests/mgl/served_guide_examples_check.cpp check that plan prompt versions 1, 2, 3, 5 and 6 carry the older reference with its recorded SHA-256 and versions 4 and 7 the served one (FR-004)
- [x] T007 [US2] Let tools/repo_check/checks/model_ref_single_source.cpp check that both reference hashes are written in one header only, with a planted copy of the served one in its self test

## Phase 4: Polish

- [x] T008 Say in docs/mgl/README.md, docs/mgl/grammar.md and docs/mcp/README.md which text is served and which older one old requests keep (FR-007)
- [x] T009 Serve the older text again at each of the two call sites, record the failing test in quickstart.md, restore the code (SC-003)
- [x] T010 Run the language, prompt, command line and MCP tests and record the results in specs/3809-mg-3809-served-mgl-guide-lint-clean/quickstart.md

## Dependencies

T001 and T002 before T003; T004 and T005 after T003; T006 after T002; T007 and T008 at any time; T009 and T010 last. T007 and T008 touch other
files than the rest and can be done side by side with it.

## Implementation strategy

User Story 1 is the smallest useful step; User Story 2 guards it and is delivered with it.

## Phase 6: Convergence

- [ ] T011 Say on docs/mcp/README.md that plan prompt versions 1 to 3, 5 and 6 keep the older reference per FR-007 (partial)
