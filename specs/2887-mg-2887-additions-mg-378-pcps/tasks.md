# Tasks: MG-2887 An edited AI draft is tracked through approval

**Input**: spec.md, plan.md, data-model.md, contracts/draft-source.md, research.md, quickstart.md

## Phase 1: Setup

- [X] T001 Confirm the MG-378 fixture registration `core.workspace_revision_metadata_standalone` in tests/workspace_versions.cmake (no new registration needed)

## Phase 2: Foundational

- [X] T002 Add `DraftSource{revision, hash}`, `ChangeRequest::draftSource` ("kind approval only; must exist") and `RevisionMetadata::draftSource` / `editedBeforeApproval` in include/midigenesis/workspace/service.h

## Phase 3: User Story 1 - an edited draft is credited to both (P1)

- [X] T003 [US1] Validate `draftSource` in the shared commit/stage check (`ws.service.draft_source` for another kind or a missing version) in src/workspace/service.cpp
- [X] T004 [US1] Write `draft_source` {"revision","hash"} into the commit record only when set in src/workspace/service.cpp
- [X] T005 [US1] Read it in `revisionMetadata` (known key; exact shape; operation approval; hash equal to the draft's when the draft exists) and derive `editedBeforeApproval` in src/workspace/service.cpp
- [X] T006 [US1] Fixture rows: an approval of an edited draft naming it (edited = yes, provider kept, draft and hash recorded) and an unchanged approval naming it (edited = no); the prompt sentinel absent from every record, in tests/core_standalone/workspace_revision_metadata_check.cpp

## Phase 4: User Story 2 - nothing changes elsewhere (P1)

- [X] T007 [US2] Fixture: existing rows carry no draft source; refusals on a manual edit, an agent patch and a missing version (stage and commit, nothing stored); a damaged `draft_source` in a stored record is reported as damaged, in tests/core_standalone/workspace_revision_metadata_check.cpp

## Phase 5: Polish

- [X] T008 Build mg_core_tests; run `^core\.workspace_` (the workspace core suites, including the F6-9 record checks); confirm no golden changed

## Dependencies

T002 first; T003-T005 after T002; T006-T007 after T005; T008 last.
