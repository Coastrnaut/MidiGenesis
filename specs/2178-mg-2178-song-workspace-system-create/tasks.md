# Tasks: Version record chain checked from the first version (MG-2178)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/validate-revision-chain.md

**Test regex (targeted run)**: `^(backlog\.cap_0542a\.ac01_(verify_revision_and_provenance_hashes|validate_folder)|backlog\.cap_0262\.ac01_audit_chain_detects_edit|workspace\.rescue_procedure|core\.workspace_service_standalone|test_ws_cli_audit_chain|governance\.r6_test_honesty)$`

## Phase 1: Setup

- [ ] T001 Write RESUME.md (stage, open tasks) in specs/2178-mg-2178-song-workspace-system-create/RESUME.md

## Phase 2: Foundational

- [ ] T002 Add migration src/workspace/schema/NNNN_revision_record_chain.sql (next free number at implement time; 0012/0013 are planned by MG-2529/MG-2449) with `ALTER TABLE revisions ADD COLUMN record_hash TEXT CHECK (record_hash IS NULL OR (length(record_hash) = 64 AND record_hash NOT GLOB '*[^0-9a-f]*'))`; pin its SHA-256 in src/workspace/schema.cpp; add the row to the migration table in docs/architecture/README.md (~line 783)
- [ ] T003 Add `std::optional<std::string> recordHash` ("64 lowercase hex; nullopt = unchained") to RevisionRecord and `StoreReader::revisionsInSequence()` in include/midigenesis/workspace/store.h; keep both in MemoryWorkspaceStore (src/workspace/store.cpp) and read/write `record_hash` in src/workspace_qt/sqlite_store.cpp (NULL → nullopt)
- [ ] T004 Create include/midigenesis/workspace/revision_chain.h and src/workspace/revision_chain.cpp: `revisionRecordHash(record, parentHashes)` per research R3 field order (length-prefixed, "-" for absent values and unchained parents) using `sha256Hex` (include/midigenesis/core/project.h), and `verifyRevisionChain(revisions)` returning RevisionChainReport (data-model.md)

## Phase 3: User Story 1 - validate finds a changed version record (P1)

**Independent test**: `backlog.cap_0542a.ac01_verify_revision_and_provenance_hashes`, `backlog.cap_0542a.ac01_validate_folder`

- [ ] T005 [US1] Set `recordHash` before both `insertRevision` calls in src/workspace/service.cpp (root at create ~l.471 with no parents; commit ~l.832 reading each parent's stored recordHash in the same write transaction)
- [ ] T006 [US1] Validate: after the audit-chain block in src/cli_ws/ws_cli.cpp read `revisionsInSequence()`, call `verifyRevisionChain`, add `revisionChain` to JSON and one text line, and a `revision_chain_broken: version <id>: <reason>` problem per broken version (at most 20 listed, `moreBroken` count) per contracts/validate-revision-chain.md; existing fields and exit codes unchanged; read-only
- [ ] T007 [US1] Qt-free check tests/core_standalone/revision_chain_check.cpp on MemoryWorkspaceStore: untouched 5 versions on 2 branches intact; each of 8 field edits (author, reason, scope, parents, createdAt, engineVersion, build record, content reference) on the first, a middle and the newest version reported at that version (24/24, `fields_changed`, dependants `parent_link_changed`); delete and swap broken; damaged value `hash_damaged`; missing parent `parent_missing`; planted fault (verifier recomputes from edited fields and accepts) must fail; prints "revision_chain_check: OK"
- [ ] T008 [US1] Folder slot `revisionChainDetectsEdit` in tests/workspace_qt/test_ws_cli_audit_chain.cpp: real song folder, SQL edit of one version's author, `midigenesis_ws validate --json` reports it; a restored copy (restoreCopyAsNewWorkspace) keeps the chain intact

## Phase 4: User Story 2 - older versions and the honest limit (P2)

**Independent test**: cases in `backlog.cap_0542a.ac01_verify_revision_and_provenance_hashes`

- [ ] T009 [US2] Cases in tests/core_standalone/revision_chain_check.cpp: 3 pre-feature versions (recordHash nullopt) then 2 chained → 3 unchained, 2 chained, no problem; a folder of only pre-feature versions → status none, 0 problems; a chained child of an unchained parent is checked
- [ ] T010 [US2] Validate row in docs/cli/README.md (~line 4081) names the version record chain and adds the trusting-reader sentence from contracts/validate-revision-chain.md

## Phase 5: Polish

- [ ] T011 Register `backlog.cap_0542a.ac01_verify_revision_and_provenance_hashes` (`mg_test_program(mg_core_tests revision_chain_check core_standalone/revision_chain_check.cpp)` linked to mg_core, as tests/candidate_comparison.cmake does for ab_audition_check; PASS_REGULAR_EXPRESSION "revision_chain_check: OK", TIMEOUT 300) in tests/workspace/CMakeLists.txt and `backlog.cap_0542a.ac01_validate_folder` (test_ws_cli_audit_chain revisionChainDetectsEdit) in tests/workspace_cli.cmake; add an honesty entry in tests/r6/end_user_paths/honesty-reasons.json and a row in tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops it
- [ ] T012 Time validate on a planted 1,000-version folder before and after (SC-004, at most 2 s slower) and write the figures in plan.md Results
- [ ] T013 Build the needed targets, run the test regex above, fill plan Results in specs/2178-mg-2178-song-workspace-system-create/plan.md, delete RESUME.md

## Dependencies

T002 → T003 → T004 → T005 → T006; T007 after T005; T008 after T006; US2 after T004. Polish last.
Parallel: T007 and T010 touch different files [P after T005].

## Strategy

MVP is US1 (the AC). US2 adds the old route and the documented limit. No splits.
