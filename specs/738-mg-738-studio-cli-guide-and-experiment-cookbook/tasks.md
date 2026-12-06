# Tasks: Studio CLI guide and experiment cookbook (MG-738)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/docs-check.md, quickstart.md
**Tests**: required (test-first: the check program is the test).

## Phase 1: Setup

- [X] T001 Create tests/cli/studio/docs/docs.cmake (included from tests/CMakeLists.txt) registering governance.r6_cli_docs (mode docs, repo root) and docs.r6_cli_cookbook_runs (mode cookbook, midigenesis_ws or `none`, work folder, transcript r6_cli_cookbook_transcript.txt) on the mg_core_tests program r6_cli_docs_check (links mg_studio_cli, mg_core)

## Phase 2: Foundational

- [X] T002 Markdown readers in tests/cli/studio/docs/docs_check.cpp: rows of a table under a heading, fenced blocks with their info string (`sh recipe=<family>`, `jsonl file=<name>`, `json file=<name>`), recipe line parsing (`midigenesis_ws <args> # exit <N> [<json.path>=<value> ...]`, double quotes group, placeholders {songs} {mocks} {work})

## Phase 3: User Story 1 - Guide (P1)

- [X] T003 [US1] Mode docs in tests/cli/studio/docs/docs_check.cpp: the `### Command index` rows of docs/cli/README.md equal `builtinRegistry().rows()` both ways (DOCS undocumented / unknown); `## Error codes` rows equal `studioErrorCodes()` (DOCS error_code); `## Exit codes` lists every `exitTable()` code with its key (DOCS exit_table); every `studio <words>` in a cookbook recipe line is a command (DOCS unknown); families exactly ablation, calibration, persistence, edit-contracts, provider-fault-grid, album (DOCS recipe); `--provider` only mock: or replay: (DOCS provider)
- [X] T004 [US1] Rewrite the studio section of docs/cli/README.md: overview, opening a song, envelope, determinism flags, provider and consent rules, script mode, link to the parity report, and `### Command index` with one row per studio command and its catalog link

## Phase 4: User Story 2 - Cookbook (P1)

- [X] T005 [US2] Mode cookbook in tests/cli/studio/docs/docs_check.cpp: per recipe a fresh {work}, file blocks written, lines run in order with {work} as working folder, exit and value checks, transcript, `skip: ...` without midigenesis_ws
- [X] T006 [US2] Write docs/lab/reference/cli/cookbook-experiments.md: six recipes (purpose, command block, what to read, optional real-provider extension named and not run)

## Phase 5: Polish

- [X] T007 Build, run both tests and the governance/docs tests; negative runs (a wrong `# exit`, a removed index row) fail; write `.autonomy/evidence/MG-738/named-tests.log`

## Dependencies

T001-T002 first; T003 before T004 (test-first); T005 before T006; US1 and US2 share the program file, so they run in order.

## Parallel

T004 (docs) and T006 (cookbook) are different files once the checks exist.

## Strategy

MVP is US1 (guide and its check); the cookbook follows in the same program.

## Phase 6: Convergence

- [ ] T008 Align the placeholder names in specs/738-mg-738-studio-cli-guide-and-experiment-cookbook/spec.md (Clarifications and Key Entities: `{fixtures}`) with the plan, data model, cookbook and checker (`{songs}` the Round 6 test songs, `{mocks}` the mock provider scripts, `{work}`), per Clarification Q4 / Key Entities (contradicts)
