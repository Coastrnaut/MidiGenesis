# Tasks: MCP authoring and keeping work

**Input**: Design documents from `specs/626-mg-626-mcp-authoring-and-keeping-work/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/mcp-authoring.md, quickstart.md

**Tests**: test-first (constitution V): the Qt-free check and QtTest additions are written and run red before the
implementation; the red-phase log goes to `.autonomy/evidence/MG-626/red-phase.log`.

## Phase 1: Setup

- [X] T001 Create `.autonomy/evidence/MG-626/` and record the source revision (`git rev-parse HEAD`) in `.autonomy/evidence/MG-626/source-revision.txt`

## Phase 2: Foundational (tests first)

- [X] T002 Write the Qt-free check `tests/core_standalone/mcp_authoring_check.cpp` covering: the 4-call song journey (song.read -> mgl.compile_candidate -> song.export refused `mcp.song.not_approved` with main unchanged -> TEST-SIMULATED person approval via `ws::acceptStoredCandidate` -> song.export returning MGL text + SMF whose SHA-256 match), zero path arguments, locked-note refusal, stale-token refusal, plan-declared lock refusal, hash-mismatch export refusal, target conflict (`mcp.compile.target`), session compile with and without project (deterministic revision, locked track refusal, invalid MGL `mcp.compile.invalid`), documented transaction ops equal to loader-accepted ops, closed-schema refusal of `path`/`file`/`actor` arguments
- [X] T003 Register `core.mcp_authoring_standalone` (PASS_REGULAR_EXPRESSION "mcp_authoring_check: OK") in `tests/workspace_bridges.cmake`
- [X] T004 [P] Add `refineKeep` to `tests/unit/test_mcp_evolution.cpp`: registry class (CandidateWrite, caps candidate.write+score.read), denied without grant, kept candidate score equals refine preview best (same seed), locked notes unchanged, repeat gives same revision, `evolve.refine` unchanged
- [X] T005 Build Release + core release with stub-free sources and run the new tests; save the failing output as `.autonomy/evidence/MG-626/red-phase.log`

## Phase 3: User Story 1 - MGL text to an approved, exported song (P1) MVP

**Independent test**: `ctest --preset windows-msvc-core-release -R mcp_authoring`

- [X] T006 [US1] Add `song.export` (caps score.read, ReadOnly; input `candidate_revision`, `candidate_hash` "64 hex"; outputs per contracts/mcp-authoring.md; `mcp.song.not_approved` when no user-authored `approval` version with resultHash == candidate hash exists on the origin branch after the candidate) in `src/mcp/song_workspace_tools.cpp`
- [X] T007 [US1] Implement the song target of `mgl.compile_candidate` (`orch::wb::loadPlan` over the head score, `ws::compiledEnvelope`, `ws::saveCandidate` stem `assistant/mgl`, reason <= 500 bytes) in `src/mcp/authoring_tools.cpp`
- [X] T008 [US1] Register authoring tools in `builtinRegistry()` in `src/mcp/tool_registry.cpp` and declare `registerAuthoringTools` in `include/midigenesis/mcp/workspace.h`; update header comment of `include/midigenesis/mcp/song_workspace.h`

## Phase 4: User Story 2 - session candidates from MGL text (P1)

- [X] T009 [US2] Add `Candidate::origin`/`replay`, `WorkspaceSessions::createSessionProject` and `storeCandidate` (limits, ids, diff) in `include/midigenesis/mcp/workspace.h` and `src/mcp/workspace.cpp`
- [X] T010 [US2] Implement the session target of `mgl.compile_candidate` (compile over the opened score with `CompileOptions::base`, `orch::lockViolations` audit -> `mcp.compile.locked`, session project when no `project_id`) in `src/mcp/authoring_tools.cpp`

## Phase 5: User Story 3 - keep the refinement's best (P2)

- [X] T011 [US3] Factor the `evolve.refine` body into a shared function and add `evolve.refine_keep` storing the best state through `storeCandidate` (origin `evolve_refine`, replay = compact request JSON) in `src/mcp/evolution_tools.cpp`

## Phase 6: User Story 4 - documented transaction operations (P2)

- [X] T012 [US4] Add `transactionOpsDoc()` (the four ops with fields) in `src/mcp/authoring_tools.cpp` / `src/mcp/tool_support.h` and use it in the `transaction` description of `candidate.create` (`src/mcp/workspace_tools.cpp`) and the `patch` description of `edit.preview`/`edit.apply` (`src/mcp/edit_tools.cpp`)

## Phase 7: Polish

- [X] T013 Re-run `cmake --preset windows-msvc` and `windows-msvc-core` (new source file under the glob), build Release + core release, run targeted ctest `mcp|candidate|workspace|cli\.`; save logs in `.autonomy/evidence/MG-626/`
- [X] T014 [P] Regenerate `docs/mcp/tool-catalog.md` with `midigenesis_mcp --print-catalog` and update `tests/fixtures/mcp/interop/*.expected.jsonl`, recording why in `.autonomy/evidence/MG-626/fixtures-why.md`
- [X] T015 [P] Document the authoring journey and transaction operations in `docs/mcp/protocol.md`
- [X] T016 Confirm per-role tool subsets (MG-611) unchanged (`ctest -R role`) and commit scoped

## Optional real validation (not run; owner-gated)

- A real Claude Code session against `midigenesis_ws_mcp --grant-propose` with the person approving in the studio.
  Needs the owner at the studio; not performed by this agent.

## Dependencies

T001 -> T002..T005 (red) -> US1 (T006-T008) and US2 (T009-T010) -> US3 (T011, needs T009) -> US4 (T012) -> T013-T016.
US1 and US2 share `authoring_tools.cpp` (sequential). T004 parallel with T002.

## Requirement map

FR-001/012 T002,T007,T010; FR-002 T009,T010; FR-003 T007; FR-004 T004,T011; FR-005 T002,T012; FR-006 T006;
FR-007/009 T002; FR-008 existing export tools (unchanged); FR-010 T014; FR-011 T016; SC-001..004 T002; SC-005 T013.

## Phase 8: Convergence

- [X] T017 Align the session output field name (`warnings`) in contracts/mcp-authoring.md with src/mcp/authoring_tools.cpp per contracts/mcp-authoring.md (partial)
- [X] T018 Add the "approved, then the song changed" export case to tests/core_standalone/mcp_authoring_check.cpp per Spec Edge Cases (partial)
- [X] T019 Add a no-change refusal case (`mcp.evolve.no_change`, nothing stored) to tests/unit/test_mcp_evolution.cpp refineKeep per contracts/mcp-authoring.md (partial)
