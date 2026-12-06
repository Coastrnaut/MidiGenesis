# Tasks: Batch and script mode with transactional execution and transcript (MG-697)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/studio-script.md, quickstart.md
**Tests**: requested (test-first): core.r6_studio_script_atomic, core.r6_studio_script_refs, cli.r6_studio_script,
cli.r6_studio_replay, cli.r6_studio_script_kill_census

## Phase 1: Setup

- [X] T001 Create the folder tests/cli/studio/script/ with the 24 authored census scripts census/main-01.jsonl .. main-24.jsonl (5 lines each) and their ops files under tests/cli/studio/script/census/ops/
- [X] T002 [P] Write docs/cli/schema/studio-script.schema.json ($defs line, header, record, summary; record requires request_sha256, exit, result_sha256, content_hash keys)

## Phase 2: Foundational

- [X] T003 Add `executeRequest` (params schema, base-revision check, handler, response envelope, exit code) and the line options to src/cli/studio_core.h / src/cli/studio_core.cpp without changing run()'s behaviour
- [X] T004 Add flags `atomic`, `continue-on-error` and options `script`, `transcript` to run()'s parser and params forwarding in src/cli/studio_core.cpp; add the studio.script.* / studio.replay.* / studio.usage.replay_project error codes to the studio error table

## Phase 3: User Story 1 - all-or-nothing script (P1)

**Independent test**: core.r6_studio_script_atomic
- [X] T005 [US1] Write tests/cli/studio/script/studio_script_core_check.cpp mode `atomic` (passing script commits once, planted failing line commits 0 and keeps the draft, continue-on-error, no-change script, per-line mode, stale target, pre-check refusals) and register core.r6_studio_script_atomic in tests/cli/studio/script/script.cmake
- [X] T006 [US1] Implement `studio run` in src/cli/studio_script.cpp (script read + pre-checks: size <= 4 MiB and <= 10 000 lines, parse, nested, unknown, consent; draft branch `script-<12 hex>` with `-n` suffix; per-line execution; one restore commit guarded by the start head; result object; first failing line's exit code)
- [X] T007 [US1] Register the command in src/cli/studio_commands.cpp and src/cli/studio_core.h with its catalog record

## Phase 4: User Story 2 - references (P1)

**Independent test**: core.r6_studio_script_refs
- [X] T008 [US2] Add mode `refs` to tests/cli/studio/script/studio_script_core_check.cpp (valid ref, later line, line 0, missing path, failed line, array index) and register core.r6_studio_script_refs
- [X] T009 [US2] Implement `$ref` resolution (exact single-key object, 1-based earlier ok line, dotted path, decimal key indexes arrays) in src/cli/studio_script.cpp

## Phase 5: User Story 3 - transcript and replay (P1)

**Independent test**: cli.r6_studio_script, cli.r6_studio_replay
- [X] T010 [US3] Write tests/cli/studio/script/studio_script_cli.cmake modes `script` (midigenesis_ws on a temporary project: atomic commit once, planted failure unchanged, transcripts validated against the schema, a record without its hashes rejected) and `replay` (fixture run + replay identical; altered transcript differs; pins and start refusals) and register cli.r6_studio_script, cli.r6_studio_replay
- [X] T011 [US3] Implement the transcript (header with build identity, binary sha256 informational, script sha256, start, seed, clock; line records; summary) written via writeOutput in src/cli/studio_script.cpp
- [X] T012 [US3] Implement `studio replay` (pins, start, `--project` needs `--dry-run`, per-line identity, build_match warning) in src/cli/studio_script.cpp and register it

## Phase 6: User Story 4 - kill census (P1)

**Independent test**: cli.r6_studio_script_kill_census
- [X] T013 [US4] Add the test-only line probe (`setScriptProbeForTest`) and the commit probe point to src/cli/studio_script.cpp
- [X] T014 [US4] Write tests/cli/studio/script/kill_census.cpp (parent + child modes, SqliteWorkspaceStore with statement hook, TerminateProcess, reopen + verifyGraph, rerun comparison, per-line partial state, report file r6_studio_script_kill_census.txt) and register cli.r6_studio_script_kill_census (RUN_SERIAL, TIMEOUT 1800) in tests/cli/CMakeLists.txt

## Phase 7: Polish

- [X] T015 Add `run` and `replay` to tests/cli/studio/audit/coverage-map.json; regenerate docs/lab/reference/cli/command-catalog.md and the studio action audit (docs/lab/reference/cli/studio-action-audit.json/.md)
- [X] T016 Document the commands in docs/cli/README.md (script mode section)
- [X] T017 Build Release, run the five named tests and governance/docs checks; record the transcripts and census report for .autonomy/evidence/MG-697/

## Dependencies

T001-T004 before all stories; US1 (T005-T007) before US2-US4; US3 and US4 independent after US1; Polish last.

## Parallel examples

T001 and T002 in parallel; T008 and T010 (different files) in parallel after T007.

## Implementation strategy

MVP = US1 (atomic run); then refs, transcript/replay, kill census, polish.

## Converge (2026-12-05)

Assessed against spec FR-001..016 and SC-001..005: no unbuilt work. Notes: core tests are registered in
tests/core/CMakeLists.txt (not a script.cmake) and the cli tests are a C++ program (r6_studio_script_cli) rather than a
cmake driver; behaviour as specified. Evidence: .autonomy/evidence/MG-697/ (kill census report: 216 atomic runs, every
one none-or-every, 167 reruns identical, 24 per-line partial, 0 integrity errors, 0 lost versions; pass/fail transcripts
and a replay transcript).
