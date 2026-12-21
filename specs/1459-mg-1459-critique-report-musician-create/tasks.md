# Tasks: Critique report with the local Qwen critic (MG-1459, AC-2)

**Input**: spec.md, plan.md, contracts/critique-run-local.md, data-model.md

## Phase 1: Foundational

- [X] T001 Move the endpoint parser and loopback name check into src/cli/studio/studio_local_endpoint.h (inline, namespace mg::studio) and use it from src/cli/studio/studio_critique_s5a.cpp with no behaviour change
- [X] T002 Add the exit row `studio.provider.unavailable` -> 7 (refused) to the code table and to exitCodeFor in src/cli/studio/studio_core.cpp

## Phase 2: User Story 1 - critique with my local model (P1)

- [X] T003 [US1] Add the HostLocalCritic adapter (ai::ModelProvider over Host::localModel, keeps the last outcome, local capabilities, never remote) in src/cli/studio/studio_critique.cpp
- [X] T004 [US1] In cmdCritiqueRun: `--provider local:qwen` selects the role critic; parse --endpoint/--model/--timeout-s (usage error studio.usage.local_option without local:qwen); consent (8), loopback (7), host network code (7); dry run stops before sending; provenance with class local, remote false, is_mock false, cost 0, endpoint, model, sent, in src/cli/studio/studio_critique.cpp
- [X] T005 [US1] Catalog params (endpoint, model, timeout_s, provider description), exit codes {.., 8} and an example for the local refusal in src/cli/studio/studio_critique.cpp

## Phase 3: User Story 2 - refused, never switched (P1)

- [X] T006 [US2] Map a host failure with nothing sent and code studio.provider.failed to studio.provider.unavailable (7); keep not_loopback (7) and timeout/failed after sending (10); nothing recorded on any failure, in src/cli/studio/studio_critique.cpp
- [X] T007 [US1] [US2] Write tests/cli/studio/critique/critique_local_check.cpp: mode `core` (in-process, stand-in host function, no socket: success, unreachable, sent-then-failed, no host network code, usage) and mode `ws` (midigenesis_ws against a planted loopback stand-in on its own port with a scratch consent store: no consent 0 connections, non-loopback 0 connections, success one request and one staged critique, closed port exit 7 with a cloud key variable set, dry run 0 connections)
- [X] T008 [US1] [US2] Register core.studio_critique_local_qwen and cli.studio_critique.local_qwen in tests/cli/studio/critique/critique.cmake (the ws test in Qt builds only)

## Phase 4: Polish

- [X] T009 Document the local critic options and refusals in docs/cli/README.md (studio critique section); regenerate the interface index; honesty entry for the new driver in tests/r6/end_user_paths/honesty-reasons.json; dropped-list row if the core filter drops the new test
- [X] T010 Build the needed targets and run the targeted tests (quickstart.md)

## Dependencies

T001, T002 -> T003 -> T004 -> T005, T006 -> T007 -> T008 -> T009 -> T010. MVP: T001-T008.

## Phase 5: Convergence

- [X] T011 Regenerate tests/resources/generated/reference/cli/command-catalog.md and cli-reference.md from the catalog (mg_core_tests r6_studio_catalog_check docs/cli_reference ... --write) so they list --endpoint, --model, --timeout-s and the local example per FR-011 (missing)
- [X] T012 Keep the tests as built: the in-process cases are mode `local` of tests/cli/studio/critique/critique_check.cpp and the loopback cases are tests/cli/studio/critique/critique_local_ws_check.cpp (in place of the single critique_local_check.cpp named in T007); the registered names are unchanged, per T007 (contradicts)
