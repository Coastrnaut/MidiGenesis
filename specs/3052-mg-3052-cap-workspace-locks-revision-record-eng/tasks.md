# Tasks: Revision record keeps identity across cosmetic renames (MG-3052)

**Input**: specs/3052-mg-3052-cap-workspace-locks-revision-record-eng/ (spec, plan, research, data-model, contracts/music-identity.md, quickstart)

**Tests**: requested (SC-001..SC-003). Feature test regex: `^backlog\.mg_3052\.` (also rerun `^cli\.r6_studio_branch$` unchanged)

**Splits**: none.

## Phase 1: Setup

- [ ] T001 Read include/midigenesis/core/score.h (Composition, Track name/group, Section label, `locked` flags, metadata), include/midigenesis/core/region_locks.h (metadata "locks.regions"), include/midigenesis/workspace/store.h (RevisionRecord hashes), include/midigenesis/workspace/version_diff.h (diffEnvelopes) and src/cli/studio/studio_branch.cpp `cmdRevisionShow` (~308) and its output schema (~604)

## Phase 2: Foundational

- [ ] T002 Create include/midigenesis/workspace/music_identity.h and src/workspace/music_identity.cpp (mg_core, no Qt): `musicIdentity(score)` = 64 lowercase hex sha256 (`sha256Hex`, core/project.h) of "mg.music_identity/1\n" + `toJson(copy).dump()`, where copy has title, every track name and group, every section label emptied, every `locked` flag false, and metadata "locks.regions" erased
- [ ] T003 In the same files add `cosmeticOnly(child, childScore, parent, parentScore)`: "false without a parent; else envelopeHash != parent's AND music_identity, lockHash, constraintHash, planHash == parent's (first parent)"

## Phase 3: User Story 1 - a rename keeps the music identity (P1)

**Independent test**: `backlog.mg_3052.ac01_identity_kept_across_cosmetic_renames`.

- [ ] T004 [US1] Create tests/core_standalone/music_identity_check.cpp (a `WorkspaceService` over `MemoryWorkspaceStore` from workspace/store.h, as tests/ai/scope/content_scope_check.cpp does): mode `renames` commits a planted song, then a track rename, a section rename and a title change as three versions through `commit`; each version's musicIdentity equals the first and cosmeticOnly is true; `diffEnvelopes(parent, child)` shows one changed track with fields == ["name"] for the track rename, no changed track for the other two, and zero note changes in all three; a fourth version renaming a track and moving one note by one tick has a different identity and cosmeticOnly false; a fifth version that only locks a track has an equal identity and cosmeticOnly false; prints `music_identity_check: OK renames`
- [ ] T005 [US1] Add `music_identity` and `cosmetic_only` after `score_hash` in `cmdRevisionShow` in src/cli/studio/studio_branch.cpp (parent read with `snapshotAt(parents[0])`; `cosmetic_only` false without a parent) and add both as optional properties to the revision show output schema (~604); every existing field unchanged
- [ ] T006 [US1] Create tests/cli/studio/reports/revision_identity_check.cpp (built with `mg_reports_program`): runs `revision show` through the studio command layer on a workspace with a track rename and asserts `music_identity` equals the parent's, `cosmetic_only` is true, and every pre-existing field is present; prints `revision_identity_check: OK show`

## Phase 4: User Story 2 - rename chain (P2)

**Independent test**: `backlog.mg_3052.ac01_rename_chain_round_trip`.

- [ ] T007 [US2] Mode `chain` in tests/core_standalone/music_identity_check.cpp: rename A to B, B to C, C to A; 4 versions share one identity and the last version's envelopeHash equals the first's; prints `music_identity_check: OK chain`

## Phase 5: Planted rejection

- [ ] T008 Mode `planted` in tests/core_standalone/music_identity_check.cpp: (a) a rename that re-creates the track with new StableIds and the same notes: the oracle "ids kept" (diffEnvelopes shows no added or removed track) fails on it; (b) a test-local identity that keeps track names: the oracle "identity equal across a rename" fails on it; both rejected, the real identity accepted; prints `music_identity_check: OK planted`

## Phase 6: Registration and polish

- [ ] T009 Register in tests/workspace/CMakeLists.txt: `mg_test_program(mg_core_tests music_identity_check core_standalone/music_identity_check.cpp)`, link mg_core, `mg_apply_flags`, tests `backlog.mg_3052.ac01_identity_kept_across_cosmetic_renames` (renames), `backlog.mg_3052.ac01_rename_chain_round_trip` (chain), `backlog.mg_3052.ac01_planted_identity_break_rejected` (planted), each PASS_REGULAR_EXPRESSION `music_identity_check: OK <mode>`; in tests/cli/studio/reports/reports.cmake `mg_reports_program(revision_identity_check)` and `mg_reports_test(backlog.mg_3052.ac01_revision_show_fields revision_identity_check show)`
- [ ] T010 Add honesty-reasons and core-step-dropped rows if the core filter drops the new tests; re-configure (new sources), build through the build token; run `ctest -R "^backlog\.mg_3052\.|^cli\.r6_studio_branch$"`

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010. T006 needs T005; T007 and T008 need T003.

## Parallel opportunities

T005/T006 (CLI files) and T007/T008 (core test file) touch different files after T004.

## Implementation strategy

MVP: T002-T004 (identity and cosmetic mark proven in core), then the revision show fields, then the chain and planted cases.
