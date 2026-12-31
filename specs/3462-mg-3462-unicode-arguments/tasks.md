# Tasks: Programs accept file paths with any letters on Windows (MG-3462)

**Input**: specs/3462-mg-3462-unicode-arguments/ (spec.md, plan.md, research.md, data-model.md, quickstart.md)
**Tests**: requested (FR-006): one CTest, cli.unicode_paths.

## Phase 1: Setup

- [X] T001 Move tools/repo_check/utf8_arguments.manifest to cmake/utf8_arguments.manifest with git mv (content unchanged) and point mg_repo_check at it in tools/repo_check/CMakeLists.txt (MSVC only)

## Phase 2: Tests first

- [X] T002 Write tests/cli/unicode_paths.cmake per plan "Test design" steps 1-8 (folder `Zażółć 日本語` and an ASCII twin under DIR, removed at start; exit-code judged, FATAL_ERROR on any failed check, summary line `cli.unicode_paths: OK (N checks)`) and register cli.unicode_paths in tests/cli/CMakeLists.txt with EXE paths of midigenesis, midigenesis_mcp, midigenesis_visualhost and mg_repo_check, CHART=${MG_FIXTURE_DIR}/chart/funk-002.mgchart (VISUALHOST only `if(TARGET midigenesis_visualhost)`, analysis U1), no PASS_REGULAR_EXPRESSION, TIMEOUT 300; run it once before T003 and record that steps 1-5 fail with the Unicode mapping error

## Phase 3: User Story 1 - the command-line program (P1)

- [X] T003 [US1] Add `target_sources(midigenesis PRIVATE "${PROJECT_SOURCE_DIR}/cmake/utf8_arguments.manifest")` under `if(MSVC)` in src/CMakeLists.txt

## Phase 4: User Story 2 - MCP server, visual host, repository checker (P2)

- [X] T004 [US2] Add the same manifest to midigenesis_mcp in src/CMakeLists.txt and to midigenesis_visualhost in src/visualhost/CMakeLists.txt (MSVC only)

## Phase 5: Polish

- [X] T005 Reconfigure, build Release, run cli.unicode_paths plus cli.generate, cli.validate_generated, cli.chart_diagnostics, governance.repo_search_selftest and `^(mcp\.|visualhost\.)` with QT_QPA_PLATFORM=offscreen (analysis C1); write the results into quickstart.md Evidence

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 (T003 and T004 touch the same file and share the reconfigure).

## Implementation Strategy

MVP is US1 (T001-T003); US2 adds two lines. One build and one test run cover both.

## After the gate (2026-12-31, branch fix/night-small-1)

The acceptance addition of 2026-12-25 in the ledger (song.mid unchanged after `--out` with a name that differs only in an accented
letter) is step 2b of tests/cli/unicode_paths.cmake, and step 5 now compares the visual host's message, not only its exit code.
Run by hand with programs built at feb33725d3; not run in a build of this branch yet.
