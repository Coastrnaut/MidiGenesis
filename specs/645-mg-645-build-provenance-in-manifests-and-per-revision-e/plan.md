# Implementation Plan: Build provenance in manifests and per-revision engine version (MG-645)

**Branch**: `feat/mg-645-build-provenance` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/645-mg-645-build-provenance-in-manifests-and-per-revision-e/spec.md`
(R6-003; preamble sha256 `dc8e36199b71732cec657869ad5e9ba191f1385fbd008fde4e8bcef0da7026e0`).

## Summary

Record compiler full version, `/fp` mode, build type and engine version on every committed workspace revision (not only
per workspace) and print them, together with the source commit and the Qt flag, from `--version --json` of every CLI
that the R6-002 runner and the R6-230 `--bin-root` check call: `midigenesis`, `midigenesis_ws` and `midigenesis_ws_mcp`
here, all through one Qt-free helper in mg_core (R6-061 gives `midigenesis_studio_core` the same flag with the same
helper; RP-169). The reproducibility manifest of an exported bundle (`generation_settings.json`, read by
`midigenesis reproduce`) and the portable history description carry the same values.

- The engine version per revision already exists (schema 9, `revisions.engine_version`); this feature adds the other
  three per-revision values through migration `0010_revision_build_provenance.sql` (schema 10): three additive
  `NOT NULL DEFAULT 'unknown'` text columns, each 1..64 bytes, so pre-change revisions read `unknown`.
- CMake generates the provenance header at configure time (compiler id and version, the configured `/fp` flag, the Qt
  flag and the source commit); the build type comes from the per-configuration compile definition `$<CONFIG>` on the one
  source that reads it, so the multi-config Visual Studio tree reports Release or Debug correctly.
- The source commit is captured at configure time with `git rev-parse HEAD`, suffixed `-dirty` when
  `git status --porcelain` is non-empty, and `unknown` outside git or without git. Evidence builds configure fresh from a
  clean detached worktree, so it is exact there. The capture lives in a CMake module that can also run in script mode
  (`cmake -DMG_PROVENANCE_DIR=<dir> -P cmake/MidiGenesisBuildProvenance.cmake`) so the `-dirty` and `unknown` cases are
  testable without reconfiguring the build.
- `midigenesis` lists its sources explicitly (`add_executable(midigenesis cli/main.cpp cli/mgl_cli.cpp cli/judge_cli.cpp
  cli/listen_cli.cpp cli/adherence_cli.cpp)` in src/CMakeLists.txt), so this feature appends `cli/version_cli.cpp` to that
  list; the existing link check (`midigenesis` links exactly mg_core) stays unchanged.

## Technical Context

**Language/Version**: C++20 (MSVC, Visual Studio 18 2026 generator), CMake presets; Python 3 (`python -I`) for the CLI test.

**Primary Dependencies**: mg_core only for the helper, the store port, the memory store and `midigenesis`; Qt Core/Sql
only in the existing SQLite adapter (`mg_workspace_qt`) and the Qt CLIs (`midigenesis_ws`, `midigenesis_ws_mcp`).

**Storage**: Workspace SQLite schema 9 -> 10 (additive migration, pinned SHA-256); memory store (Qt-free reference).

**Testing**: CTest: `core.r6_revision_provenance` (Qt-free core_standalone check in mg_core_tests),
`cli.r6_version_json` (Python driver over the real executables and the CMake capture script); existing suites
`core.workspace_*`, `workspace.*` QtTests (SQLite upgrade), `governance.*`/`docs.*` Python checks stay green.

**Target Platform**: Windows x64 native.

**Project Type**: Desktop application with CLIs (single CMake project).

**Performance Goals**: No measurable cost: four short strings per revision row; `--version --json` prints in well under 1 s.

**Constraints**: mg_core Qt-free and network-free; offline, zero outbound connections, 0 USD; provenance values hold no
personal paths, user names or credentials (compiler id/version, mode words, config name, commit hash only).

**Scale/Scope**: One migration, one helper pair, three CLI entry points, one manifest field, two named tests.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: MSVC + CMake presets; the generated header uses `CMAKE_CXX_COMPILER_ID/VERSION`; no personal paths are written into it. |
| II Offline deterministic core | Pass: no network; the canonical MIDI and envelope hashes are unchanged (provenance lives beside, not inside, the revision envelope and the MIDI). |
| III Modular engines | Pass: the helper is in mg_core (`core` module, so `export` and `workspace` both use it without an export -> workspace edge); the CLI link checks stay unchanged. |
| IV MIDI correctness | Unaffected. |
| V Test-first | Pass: both named tests are written first and fail before the implementation (missing columns, missing JSON flag). |
| VI Honest claims | Pass: unknown values stay `unknown`, never guessed; a modified tree is marked `-dirty`. |
| VII Provenance/privacy | Pass: improves provenance; no secrets or personal data recorded. |
| Studio 2.0 durability | Pass: additive migration with the existing safety copy; old projects open read-write; no competing score. |

Post-design re-check: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/645-mg-645-build-provenance-in-manifests-and-per-revision-e/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/version-json.md, contracts/revision-provenance.md
├── checklists/requirements.md, checklists/build.md
└── tasks.md
```

### Source Code (repository root)

```text
cmake/MidiGenesisBuildProvenance.cmake        # new: source-commit capture (function + script mode), header generation
cmake/MidiGenesisWorkspaceSchema.cmake        # embeds 0010
src/CMakeLists.txt                            # generates the header, $<CONFIG> define, appends cli/version_cli.cpp
include/midigenesis/core/build_provenance.h   # new: BuildProvenance, thisBuild(), JSON (Qt-free helper)
src/core/build_provenance.cpp                 # new
include/midigenesis/workspace/revision_provenance.h  # new: stamp/read per-revision provenance, bounds
src/workspace/revision_provenance.cpp         # new
include/midigenesis/workspace/store.h         # RevisionRecord: buildCompiler, buildFpMode, buildType
include/midigenesis/workspace/schema.h        # kSchemaVersion = 10
src/workspace/schema/0010_revision_build_provenance.sql  # new migration
src/workspace/schema.cpp                      # pin 0010
src/workspace/store.cpp                       # memory store bounds (ws.store.constraint)
src/workspace/service.cpp                     # stamp root + every commit
src/workspace/commands.cpp                    # revision JSON "provenance"
src/workspace/history_manifest.cpp (+ .h)     # per-revision compiler/fp_mode/build_type when known
src/workspace_qt/sqlite_store.cpp             # read/write the three columns, integrity checks
src/export/package.cpp                        # reproducibility manifest "build"
src/cli/version_cli.cpp, src/cli/version_cli.h, src/cli/main.cpp   # midigenesis --version --json
src/cli_ws/ws_cli.cpp                         # midigenesis_ws --version --json
src/cli_ws/mcp_main.cpp                       # midigenesis_ws_mcp --version --json
tests/core_standalone/r6_revision_provenance_check.cpp  # core.r6_revision_provenance
tests/scripts/r6_version_json_check.py        # cli.r6_version_json
tests/CMakeLists.txt                          # registers both
tests/workspace_qt/test_workspace_sqlite.cpp  # schema-9 upgrade case; schema tampering tests drop the new columns
tests/workspace_qt/test_prompt_history_sqlite.cpp, tests/core_standalone/workspace_schema_check.cpp,
tests/scripts/test_workspace_schema.py, tests/scripts/test_workspace_sqlite_oracle.py,
tests/scripts/test_round3_guides_check.py, docs/guides/workspace-format.md   # schema 10 bookkeeping
```

**Structure Decision**: Boundary (P2): mg_core (Qt-free): `core` (build provenance helper), `workspace` (revision
provenance, migration, memory store), `export` (manifest); Qt-free non-core: `cli`; Qt: `cli_ws`, `workspace_qt`.
Deviation from the prompt's file list (recorded): the shared build-provenance helper lives in
`include/midigenesis/core/build_provenance.h` / `src/core/build_provenance.cpp` (not in the workspace module) so the
`export` module can use it without depending on `workspace`; `midigenesis_ws`'s `--version` handling lives in
`src/cli_ws/ws_cli.cpp` (main.cpp only forwards arguments), so `src/cli_ws/main.cpp` is unchanged.

## Design

1. **Header generation** (configure time): `mg_build_provenance_header(<out>)` writes
   `${CMAKE_BINARY_DIR}/generated/midigenesis/build_provenance_config.h` with `configure_file`-style write-if-changed:
   `MG_BUILD_COMPILER_ID`, `MG_BUILD_COMPILER_VERSION`, `MG_BUILD_FP_FLAG` (from `/fp:<mode>` in `CMAKE_CXX_FLAGS` and
   `CMAKE_CXX_FLAGS_RELEASE`, else `default`), `MG_BUILD_QT` (0/1 from `MIDIGENESIS_BUILD_QT`) and
   `MG_BUILD_SOURCE_COMMIT`. It is included only by `src/core/build_provenance.cpp`, so a new commit at reconfigure
   recompiles one file. `src/core/build_provenance.cpp` also gets `MG_BUILD_TYPE="$<CONFIG>"`.
2. **`/fp` mode**: on MSVC the helper reports the mode mg_core was actually compiled with from the compiler's predefined
   macros (`_M_FP_STRICT` -> `strict`, `_M_FP_FAST` -> `fast`, `_M_FP_PRECISE` -> `precise`); otherwise the configured flag;
   with no flag MSVC reports its documented default `precise`, other compilers `unknown`.
3. **Compiler**: `"<id> <full version>"`, e.g. `MSVC 19.50.35717.0` (CMake's `MSVC` id and `CMAKE_CXX_COMPILER_VERSION`).
4. **Helper API** (`mg::BuildProvenance`): `compiler`, `fpMode`, `buildType`, `engineVersion` (`kEngineVersion`,
   `midigenesis <version>`), `sourceCommit`, `qt`; `thisBuild()`, `toJson()`, `versionJsonLine()`.
5. **Per revision**: `RevisionRecord` gains `buildCompiler`, `buildFpMode`, `buildType` (std::string, default `unknown`).
   `stampBuildProvenance(RevisionRecord&)` sets all four values (engine version too); the service calls it for the root
   and in `writeCommit` (every commit path: edits, restores, merges, promotions). `revisionProvenance(r)` returns the four
   values with `unknown` for an absent engine version. Bounds 1..64 bytes in the memory store and the SQLite CHECK.
6. **Migration 0010**: `ALTER TABLE revisions ADD COLUMN build_compiler TEXT NOT NULL DEFAULT 'unknown' CHECK (...)`, the
   same for `build_fp_mode` and `build_type`; `PRAGMA user_version = 10`; pinned SHA-256 in schema.cpp. The SQLite
   integrity list gains checks that `build_fp_mode` and `build_type` are in their word sets.
7. **JSON surfaces**: command contract revision JSON gains `"provenance": {"compiler","fpMode","buildType",
   "engineVersion"}` (strings, `unknown` when not recorded); history description gains `compiler`, `fp_mode`,
   `build_type` per revision only when not `unknown` (older descriptions keep their digest); the reproducibility
   manifest gains `"build": thisBuild().toJson()`.
8. **CLIs**: `--version` alone prints the existing line; `--version --json` prints `versionJsonLine()` and exits 0;
   `--version` followed by anything else exits with the program's usage error code (midigenesis: `usage()` code 2,
   midigenesis_ws: `kExitUsage`, midigenesis_ws_mcp: 2) and prints no JSON.

## Data and fixtures

Existing workspace fixtures (memory store, SQLite schema tampering in the Qt suite); a two-build fixture made by
rewriting the provenance fields in a copy of a committed revision (different compiler version, `/fp` and build type) and
inserting it as a later revision of the same branch. The CLI test creates a temporary git repository (local, no
network) for the clean, `-dirty` and outside-git captures.

## Evidence

`.autonomy/evidence/MG-645/`: the fixture project's revision provenance from two builds (core check output), the
`cli.r6_version_json` output with each program's JSON, the build and test logs (command, exit code, log sha256, revision).

## Assumptions

- Untracked, non-ignored files count as uncommitted changes for `-dirty` (`git status --porcelain`), because they can
  change a build; ignored build trees do not.
- The `qt` value describes the configured tree (`MIDIGENESIS_BUILD_QT`), so `midigenesis` in the full tree reports `true`
  and in the core tree `false`.
- Single-config trees without `CMAKE_BUILD_TYPE` report build type `unknown`.
- The plain `--version` line and the `cli.version` regex stay unchanged.

## Known issues

- The source commit is captured at configure time; slot builds that are not reconfigured after new commits report the
  commit of the last configure (preamble: evidence builds configure fresh, so evidence is exact).

- Analyze D1 (LOW): constitution V names a native Debug build; slots skip Debug under the owner speed rules and B6, and
  the lead's gate compiles Debug and runs the core tests on the Release core build.
- Analyze A1 (LOW): SC-002 is measured on the schema-9 upgrade case and the older-schema tampering cases of the SQLite
  suite (the established pattern for additive migrations), not on a corpus of real user workspaces.

## Complexity Tracking

No constitution violations.
