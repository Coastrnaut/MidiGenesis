# Tasks: Build provenance in manifests and per-revision engine version (MG-645)

**Input**: Design documents from `specs/645-mg-645-build-provenance-in-manifests-and-per-revision-e/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/

**Tests**: Required (constitution V, preamble S5). Named tests (test-first): `core.r6_revision_provenance`,
`cli.r6_version_json`. Existing suites named by prefix only stay green.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [ ] T001 Register the two named tests in tests/CMakeLists.txt: `core.r6_revision_provenance` (mg_test_program in mg_core_tests from tests/core_standalone/r6_revision_provenance_check.cpp, PASS_REGULAR_EXPRESSION "r6_revision_provenance_check: OK") and `cli.r6_version_json` (Python `-I` driver tests/scripts/r6_version_json_check.py with $<TARGET_FILE:midigenesis>, `${CMAKE_COMMAND}`, the source dir, a work dir and, inside the Qt block, $<TARGET_FILE:midigenesis_ws> and $<TARGET_FILE:midigenesis_ws_mcp>; ENVIRONMENT PATH with `${MG_QT_BIN_DIR}`; PASS_REGULAR_EXPRESSION "r6_version_json_check: OK")

## Phase 2: Foundational (blocking)

- [ ] T002 Write the failing core check tests/core_standalone/r6_revision_provenance_check.cpp (all US1/US2 scenarios below) so it does not compile or fails before T005-T010
- [ ] T003 Write the failing CLI driver tests/scripts/r6_version_json_check.py (all US3/US4/US5 scenarios below) so it fails before T011-T016
- [ ] T004 Build windows-msvc-release and record the red run of both tests in .autonomy/evidence/MG-645/red.log (command, exit code)
- [ ] T005 Create cmake/MidiGenesisBuildProvenance.cmake: function `mg_capture_source_commit(<out> <dir>)` (`git rev-parse HEAD`; `-dirty` when `git status --porcelain` is non-empty; `unknown` without git or outside a checkout) and script mode printing `MG_SOURCE_COMMIT=<value>` for `-DMG_PROVENANCE_DIR=<dir>`; function `mg_build_provenance_header(<out_dir>)` writing `midigenesis/build_provenance_config.h` (MG_BUILD_COMPILER_ID, MG_BUILD_COMPILER_VERSION, MG_BUILD_FP_FLAG from `/fp:<mode>` in CMAKE_CXX_FLAGS[_RELEASE] else `default`, MG_BUILD_QT 0/1, MG_BUILD_SOURCE_COMMIT), write-if-changed
- [ ] T006 Create include/midigenesis/core/build_provenance.h and src/core/build_provenance.cpp (Qt-free): `mg::BuildProvenance{compiler, fpMode, buildType, engineVersion, sourceCommit, qt}`, `thisBuild()`, `toJson()`, `versionJsonLine()`; fpMode from `_M_FP_STRICT`/`_M_FP_FAST`/`_M_FP_PRECISE`, else the configured flag (`default` -> `unknown`); buildType from `MG_BUILD_TYPE` (empty -> `unknown`); compiler `"<id> <version>"`
- [ ] T007 Wire src/CMakeLists.txt: include the module, generate the header into `${CMAKE_CURRENT_BINARY_DIR}/generated`, add it as a PRIVATE include dir of mg_core, set `MG_BUILD_TYPE="$<CONFIG>"` on src/core/build_provenance.cpp, append `cli/version_cli.cpp` to `add_executable(midigenesis ...)` (link check unchanged)

## Phase 3: User Story 1 - Every saved version names the build that made it (P1) MVP

**Goal**: four provenance values on every committed revision. **Independent test**: `core.r6_revision_provenance`.

### Tests (in T002)

- [ ] T008 [US1] In tests/core_standalone/r6_revision_provenance_check.cpp: root and committed, restored and merged revisions carry the four values equal to `thisBuild()` (US1.1); a two-build fixture (a copy of a committed revision with compiler `MSVC 19.00.00000.0`, fp `fast`, build type `Debug` inserted as a later revision) reads back per revision with both sets distinct (US1.2); empty and 65-byte values refused with `ws.store.constraint` and nothing committed (US1.3); the history manifest round-trips known values and omits `unknown` ones with the pre-feature digest unchanged (US1.4); command contract revision JSON `provenance` object has four strings

### Implementation

- [ ] T009 [US1] Add `buildCompiler`, `buildFpMode`, `buildType` (std::string, default "unknown", "1..64 bytes") to RevisionRecord in include/midigenesis/workspace/store.h; bounds in the memory store src/workspace/store.cpp (`ws.store.constraint`, "build provenance values must be 1..64 bytes")
- [ ] T010 [US1] Create include/midigenesis/workspace/revision_provenance.h and src/workspace/revision_provenance.cpp: `stampBuildProvenance(RevisionRecord&)` (all four from `thisBuild()`), `revisionProvenance(const RevisionRecord&)` (engine version nullopt -> `unknown`), `kMaxProvenanceBytes = 64`; call the stamp in src/workspace/service.cpp for the root and in `writeCommit`
- [ ] T011 [US1] Migration src/workspace/schema/0010_revision_build_provenance.sql (three `TEXT NOT NULL DEFAULT 'unknown' CHECK (length(CAST(x AS BLOB)) BETWEEN 1 AND 64)` columns, `PRAGMA user_version = 10`), embed in cmake/MidiGenesisWorkspaceSchema.cmake, pin SHA-256 in src/workspace/schema.cpp, `kSchemaVersion = 10` in include/midigenesis/workspace/schema.h
- [ ] T012 [US1] SQLite adapter src/workspace_qt/sqlite_store.cpp: read and insert the three columns; integrity checks `build_fp_mode IN ('precise','fast','strict','unknown')` and `build_type IN ('Debug','Release','RelWithDebInfo','MinSizeRel','unknown')`
- [ ] T013 [US1] Surfaces: `provenance` object in src/workspace/commands.cpp revisionToJson; `compiler`, `fp_mode`, `build_type` (only when not `unknown`) in src/workspace/history_manifest.cpp and include/midigenesis/workspace/history_manifest.h, parsed back on import (non-empty strings only)

## Phase 4: User Story 2 - Projects saved before the change open unchanged (P1)

**Independent test**: `core.r6_revision_provenance` (unknown read) and the SQLite suite `workspace.` (in-place upgrade).

- [ ] T014 [US2] In tests/core_standalone/r6_revision_provenance_check.cpp: a revision stored without provenance (pre-change: three values `unknown`, engine version absent) reads all four as `unknown`; a new commit on top records this build's values (US2.2, US2.3)
- [ ] T015 [US2] In tests/workspace_qt/test_workspace_sqlite.cpp: a schema-9 workspace (new columns dropped, migrations > 9 deleted, user_version 9) upgrades in place, head token unchanged, old revisions `unknown`, next commit stamped, integrity problems empty (US2.1-US2.3); add the DROP COLUMN statements for the three new columns to every older-schema tampering test (test_workspace_sqlite.cpp schema-4/schema-8 cases, tests/workspace_qt/test_prompt_history_sqlite.cpp)
- [ ] T016 [US2] Schema bookkeeping: tests/core_standalone/workspace_schema_check.cpp (`kSchemaVersion == 10`), tests/scripts/test_workspace_schema.py (migration 0010 oracle: additive, rows unchanged, defaults `unknown`, bounds), tests/scripts/test_workspace_sqlite_oracle.py (DDL list), docs/guides/workspace-format.md (schema 10 row and examples) and tests/scripts/test_round3_guides_check.py (current-version mutation)

## Phase 5: User Story 3 - CLIs print build provenance as JSON (P1)

**Independent test**: `cli.r6_version_json`.

- [ ] T017 [US3] In tests/scripts/r6_version_json_check.py: each program's `--version --json` exits 0 with exactly the six keys, non-empty values, `qt` boolean, `sourceCommit` matching `^([0-9a-f]{40}(-dirty)?|unknown)$`; the programs of one tree print identical objects; plain `--version` lines unchanged; `--version --yaml` exits 2 with no JSON on stdout; no value contains a path separator (`/`, `\`, `:` outside the compiler version) or the current user name (FR-011 privacy)
- [ ] T018 [US3] Create src/cli/version_cli.h and src/cli/version_cli.cpp (`int runVersionCommand(int argc, char** argv)`; links only mg_core) and call it from src/cli/main.cpp for `--version`
- [ ] T019 [P] [US3] src/cli_ws/ws_cli.cpp: `--version --json` prints `mg::thisBuild().versionJsonLine()`; other arguments after `--version` -> `kExitUsage`
- [ ] T020 [P] [US3] src/cli_ws/mcp_main.cpp: `--version --json` prints the same line; other arguments after `--version` -> usage, exit 2

## Phase 6: User Story 4 - A modified source tree is visible (P2)

- [ ] T021 [US4] In tests/scripts/r6_version_json_check.py: create a temporary git repository (local only), run `cmake -DMG_PROVENANCE_DIR=<repo> -P cmake/MidiGenesisBuildProvenance.cmake` clean (= `git rev-parse HEAD`), after an uncommitted change (`<sha>-dirty`) and on a non-git directory (`unknown`) (US4.1-US4.3)

## Phase 7: User Story 5 - Reproduce and export manifests carry the build (P2)

- [ ] T022 [US5] In tests/scripts/r6_version_json_check.py: `midigenesis generate` + `export` a bundle into the work dir; `generation_settings.json` `build` equals `midigenesis --version --json`; `midigenesis reproduce` on a copy without `build` still runs (US5.1, US5.2)
- [ ] T023 [US5] src/export/package.cpp: `j["build"] = mg::thisBuild().toJson()` in reproducibilityManifest

## Phase 8: Polish and cross-cutting

- [ ] T024 Re-run `cmake --preset windows-msvc` (CMake changed); build windows-msvc-release (belownormal, -j 8); core-release build and tests skipped (B6, gate covers)
- [ ] T025 Test-count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_revision_provenance|cli\.r6_version_json)"` gives Total Tests: 2; run them; run the regression prefixes `core.workspace`, `workspace.`, `cli.`, `governance.`, `docs.`
- [ ] T026 Write evidence under .autonomy/evidence/MG-645/ (two-build fixture output, `cli.r6_version_json` output with each program's JSON, logs with command, exit code, log sha256, revision)
- [ ] T027 Checklist count 0 (`grep -c "\- \[ \]" checklists/*.md`), merge main (committed at once), Release build and full Release ctest (-j 8, belownormal), final report (P9)

## Dependencies & Execution Order

- Phase 1 -> Phase 2 (tests first, then helper) -> US1 -> US2 (needs the migration of US1) -> US3 (needs the helper) -> US4, US5 -> Polish.
- US3, US4 and US5 depend only on Phase 2 and can proceed after it; US2 depends on US1's migration.

## Parallel Example

- T019 and T020 touch disjoint files (ws_cli.cpp, mcp_main.cpp) and can run together after T006.

## Implementation Strategy

MVP = Phase 2 + US1 (provenance on every revision). Then US2 (compatibility), US3 (CLI JSON), US4, US5; one Release
build and the named tests after each phase; WIP commit after each phase.
