# Tasks: Revise a failed proposal from history without sending anything (MG-1297)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/revise-failed.md, quickstart.md
**Tests**: requested by the acceptance (`backlog.cap_0011.ac01_revise_failed_proposal_no_dispatch`).

## Phase 1: Setup

- [X] T001 Register `revise_failed_request_check` (mg_core_tests, links mg_core) as CTest `backlog.cap_0011.ac01_revise_failed_proposal_no_dispatch` (PASS_REGULAR_EXPRESSION "revise_failed_request_check: OK") in tests/core/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Add `std::string revises` to RevisionRequestSpec and RevisionRequestView ("written only when non-empty"; empty for older records) and declare reviseFailedRevision in include/midigenesis/orchestration/revision_request.h
- [X] T003 Write the optional `revises` key in saveRevisionRequest and read it in readAll in src/orchestration/revision_request.cpp

## Phase 3: User Story 1 - Revise a failed request from history (P1)

- [X] T004 [US1] Implement reviseFailedRevision per contracts/revise-failed.md (user only, read-only refused, unknown -> orch.revision.unknown, state not failed/refused -> orch.revision.not_failed, copy the stored spec, new text, revises link, saveRevisionRequest; no dispatch call) in src/orchestration/revision_request.cpp
- [X] T005 [US1] In tests/core_standalone/revise_failed_request_check.cpp: guided-session fixture, provider request dispatched to a counting scripted mock and finished with a failure; revise: new request saved (fields copied, text new, revises link, 0 dispatches), original view and record identical, candidate and branch heads unchanged, dispatch events +0 and mock calls +0; refused offline request revised keeps its edit and stays saved; saved/uncertain/stored refused orch.revision.not_failed with nothing written; unknown id, agent caller and key-like text refused with nothing written; two revisions of the same request are two requests

## Phase 4: User Story 2 - A revise path that sends is caught (P1)

- [X] T006 [US2] In the same check: a planted revise path that calls reviseFailedRevision then beginRevisionDispatch (consent given) and the counting mock -> the independent counts show +1 dispatch and +1 call, and the check's no-dispatch predicate fails for it

## Phase 5: Polish

- [X] T007 Build mg_core_tests and run `ctest -R "backlog\.cap_0011\.|core\.revision_request"` (the MG-505 check must still pass: old records byte-identical)

## Dependencies

T001, T002 -> T003 -> T004 -> T005 -> T006 -> T007. MVP = US1.
