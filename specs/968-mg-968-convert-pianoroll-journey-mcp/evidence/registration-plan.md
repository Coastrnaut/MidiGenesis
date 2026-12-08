# MG-968 registration plan

The slot agent applies these edits (the conversion sources and evidence are already written). Test names, pass
patterns, TIMEOUTs, RUN_SERIAL and ENVIRONMENT stay as they were; only the COMMAND and the guard change. After editing
any CMake file, re-run `cmake --preset ...` (CMAKE_SUPPRESS_REGENERATION is ON).

## 1. tests/pianoroll.cmake: core.pianoroll_keyboard_oracle

Old text (after the core.pianoroll_keyboard registration):

```cmake
if(Python3_EXECUTABLE)
    add_test(NAME core.pianoroll_keyboard_oracle
             COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/pianoroll_keyboard_oracle.py" $<TARGET_FILE:mg_core_tests> --program pianoroll_keyboard_check)
    set_tests_properties(core.pianoroll_keyboard_oracle PROPERTIES PASS_REGULAR_EXPRESSION "keyboard oracle: 768 values compared, 0 mismatches" TIMEOUT 300)
endif()
```

New text:

```cmake
mg_r7_converted_test(
    NAME core.pianoroll_keyboard_oracle
    PROGRAM pianoroll_keyboard_oracle RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/scripts/pianoroll_keyboard_oracle.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS mg_core
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/scripts/pianoroll_keyboard_oracle.py)
add_test(NAME core.pianoroll_keyboard_oracle
         COMMAND mg_core_tests pianoroll_keyboard_oracle $<TARGET_FILE:mg_core_tests> --program pianoroll_keyboard_check)
set_tests_properties(core.pianoroll_keyboard_oracle PROPERTIES PASS_REGULAR_EXPRESSION "keyboard oracle: 768 values compared, 0 mismatches" TIMEOUT 300)
```

## 2. tests/pianoroll.cmake: core.pianoroll_drums_oracle

Old text (after the core.pianoroll_drums registration):

```cmake
if(Python3_EXECUTABLE)
    add_test(NAME core.pianoroll_drums_oracle
             COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/pianoroll_drums_oracle.py" $<TARGET_FILE:mg_core_tests> --program pianoroll_drums_check)
    set_tests_properties(core.pianoroll_drums_oracle PROPERTIES PASS_REGULAR_EXPRESSION "drums oracle: 384 values compared, 0 mismatches" TIMEOUT 300)
endif()
```

New text:

```cmake
mg_r7_converted_test(
    NAME core.pianoroll_drums_oracle
    PROGRAM pianoroll_drums_oracle RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/scripts/pianoroll_drums_oracle.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS mg_core
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/scripts/pianoroll_drums_oracle.py)
add_test(NAME core.pianoroll_drums_oracle
         COMMAND mg_core_tests pianoroll_drums_oracle $<TARGET_FILE:mg_core_tests> --program pianoroll_drums_check)
set_tests_properties(core.pianoroll_drums_oracle PROPERTIES PASS_REGULAR_EXPRESSION "drums oracle: 384 values compared, 0 mismatches" TIMEOUT 300)
```

The C++ oracles carry their own GM table and keyboard rules (no product include, no product link), as the Python ones
did. `--dump-file` is test-only (mutation cases) and unused here.

## 3. tests/mcp/CMakeLists.txt: mcp.stdio_interactive, mcp.end_to_end, new mcp.adversarial_fixture_fresh, stand-in

Old text:

```cmake
# The server must answer while stdin stays open (interactive MCP clients); piping a whole file would hide buffering bugs.
find_package(Python3 3.10 COMPONENTS Interpreter)
# MG-611 core.role_toolsets_doc: mg_repo_check role-toolsets-doc, tests/repo_check/batches/r6-280.cmake (MG-862).
if(Python3_EXECUTABLE)
  add_test(NAME mcp.stdio_interactive COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mcp_interactive_check.py" $<TARGET_FILE:midigenesis_mcp>)
  set_tests_properties(mcp.stdio_interactive PROPERTIES PASS_REGULAR_EXPRESSION "mcp_interactive: OK")
  # MG-201: a scripted MCP host drives a compose-analyze-revise-export session through the real executable in both eras, offline.
  add_test(NAME mcp.end_to_end COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mcp_end_to_end.py" $<TARGET_FILE:midigenesis_mcp>)
  set_tests_properties(mcp.end_to_end PROPERTIES PASS_REGULAR_EXPRESSION "mcp_end_to_end: OK" TIMEOUT 300)
endif()
```

New text. Keep `find_package(Python3 ...)` only if another block of this file still uses Python3_EXECUTABLE; check with
`grep -n Python3 tests/mcp/CMakeLists.txt` and remove the line when nothing else uses it. `CMAKE_CURRENT_SOURCE_DIR`
in this file is tests/ (the existing commands use `.../scripts/...`); keep whatever form the old lines used.

```cmake
# The server must answer while stdin stays open (interactive MCP clients); piping a whole file would hide buffering bugs.
# MG-611 core.role_toolsets_doc: mg_repo_check role-toolsets-doc, tests/repo_check/batches/r6-280.cmake (MG-862).
mg_r7_converted_test(
    NAME mcp.stdio_interactive
    PROGRAM mcp_interactive_check RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mcp_interactive_check.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS mg_mcp
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/scripts/mcp_interactive_check.py)
add_test(NAME mcp.stdio_interactive COMMAND mg_core_tests mcp_interactive_check $<TARGET_FILE:midigenesis_mcp>)
set_tests_properties(mcp.stdio_interactive PROPERTIES PASS_REGULAR_EXPRESSION "mcp_interactive: OK")
# MG-201: a scripted MCP host drives a compose-analyze-revise-export session through the real executable in both eras, offline.
mg_r7_converted_test(
    NAME mcp.end_to_end
    PROGRAM mcp_end_to_end RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mcp_end_to_end.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS mg_mcp
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/scripts/mcp_end_to_end.py)
add_test(NAME mcp.end_to_end COMMAND mg_core_tests mcp_end_to_end $<TARGET_FILE:midigenesis_mcp>)
set_tests_properties(mcp.end_to_end PROPERTIES PASS_REGULAR_EXPRESSION "mcp_end_to_end: OK" TIMEOUT 300)
# MG-199 fixture freshness (MG-968): the cmake -P generator regenerates the adversarial fixture and compares it with
# the committed copy (CRLF read as LF).
mg_r7_converted_test(
    NAME mcp.adversarial_fixture_fresh
    SCRIPT tests/scripts/mcp_adversarial_fixture.cmake
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES
    ALLOW_LINKS
    FIXTURES "${PROJECT_SOURCE_DIR}/tests/fixtures/mcp/fuzz"
    OLD_HARNESS tests/scripts/mcp_adversarial_fixture.py)
add_test(NAME mcp.adversarial_fixture_fresh
    COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/adversarial_fixture_fresh"
            -P "${PROJECT_SOURCE_DIR}/tests/scripts/mcp_adversarial_fixture.cmake")
set_tests_properties(mcp.adversarial_fixture_fresh PROPERTIES PASS_REGULAR_EXPRESSION "adversarial fixture fresh: OK lines=28" TIMEOUT 60)
# Planted MCP server for the MG-968 mutation cases only (evidence/mutation-run.cmake); no CTest runs it.
mg_test_program(mg_core_tests mcp_buffering_standin "${CMAKE_CURRENT_SOURCE_DIR}/scripts/standins/mcp_buffering_standin.cpp")
target_link_libraries(mcp_buffering_standin PRIVATE mg_test_harness)
mg_apply_flags(mcp_buffering_standin)
```

Notes:
- The adversarial test is new, so check governance.r6_test_honesty and any test-count guard (if the suite count is
  pinned, add one). The SCRIPT path form must match what governance.r7_test_oracle_allowlist accepts for other SCRIPT
  registrations (repo-relative as in harness.cmake's comment); if other SCRIPT calls use an absolute path, follow them.
- Guard change: the two MCP tests and both piano-roll oracles no longer depend on Python3_EXECUTABLE; they run in every
  preset that builds mg_core_tests and midigenesis_mcp (the core preset too, if this file is part of it there).
- If mg_test_program cannot add sources to mg_core_tests from this directory, move the three PROGRAM registrations
  (mcp_interactive_check, mcp_end_to_end, mcp_buffering_standin) to tests/CMakeLists.txt next to the other runner
  programs and keep only add_test/set_tests_properties here.

## 4. tests/round5_journeys.cmake: docs.round5_journey_oracles(+_negative), workspace.round5_cli_journey

Old text:

```cmake
if(Python3_FOUND)
    # Build-independent oracle checker (labels, stages, numbering, privacy, canonical form) and its negative self-test.
    add_test(NAME docs.round5_journey_oracles COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/round5_journey_oracles.py")
    set_tests_properties(docs.round5_journey_oracles PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "round5 journey oracles: OK journeys=6 stages=8")
    add_test(NAME docs.round5_journey_oracles_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/round5_journey_oracles.py" --self-test)
    set_tests_properties(docs.round5_journey_oracles_negative PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "round5 journey oracles selftest: all [0-9]+ defects detected")
endif()

if(MIDIGENESIS_BUILD_QT AND Python3_FOUND AND TARGET midigenesis_ws)
    # Process journey: album sequencing and export through the real midigenesis_ws executable and SQLite store.
    add_test(NAME workspace.round5_cli_journey
        COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/round5_cli_journey.py"
                $<TARGET_FILE:midigenesis_ws> "${MG_FIXTURE_DIR}/round5_journeys" "${CMAKE_CURRENT_BINARY_DIR}/round5_cli_journey_work")
    set_tests_properties(workspace.round5_cli_journey PROPERTIES PASS_REGULAR_EXPRESSION "round5_cli_journey: OK" RUN_SERIAL TRUE TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
```

New text:

```cmake
# Build-independent oracle checker (labels, stages, numbering, privacy, canonical form) and its negative self-test.
mg_r7_converted_test(
    NAME "docs.round5_journey_oracles*"
    PROGRAM round5_journey_oracles RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/scripts/round5_journey_oracles.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES
    ALLOW_LINKS
    FIXTURES "${MG_FIXTURE_DIR}/round5_journeys/oracles"
    OLD_HARNESS tests/scripts/round5_journey_oracles.py)
add_test(NAME docs.round5_journey_oracles COMMAND mg_core_tests round5_journey_oracles "${MG_FIXTURE_DIR}/round5_journeys")
set_tests_properties(docs.round5_journey_oracles PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "round5 journey oracles: OK journeys=6 stages=8")
add_test(NAME docs.round5_journey_oracles_negative COMMAND mg_core_tests round5_journey_oracles "${MG_FIXTURE_DIR}/round5_journeys" --self-test)
set_tests_properties(docs.round5_journey_oracles_negative PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "round5 journey oracles selftest: all [0-9]+ defects detected")

if(MIDIGENESIS_BUILD_QT AND TARGET midigenesis_ws)
    # Process journey: album sequencing and export through the real midigenesis_ws executable and SQLite store.
    mg_r7_converted_test(
        NAME workspace.round5_cli_journey
        PROGRAM round5_cli_journey RUNNER mg_core_tests
        SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/scripts/round5_cli_journey.cpp"
        SUBJECT_HEADERS
        SUBJECT_LIBS mg_ws_cli mg_workspace_qt
        ALLOW_INCLUDES
        ALLOW_LINKS
        FIXTURES "${MG_FIXTURE_DIR}/round5_journeys/oracles" "${MG_FIXTURE_DIR}/album"
        OLD_HARNESS tests/scripts/round5_cli_journey.py)
    add_test(NAME workspace.round5_cli_journey
        COMMAND mg_core_tests round5_cli_journey
                $<TARGET_FILE:midigenesis_ws> "${MG_FIXTURE_DIR}/round5_journeys" "${CMAKE_CURRENT_BINARY_DIR}/round5_cli_journey_work")
    set_tests_properties(workspace.round5_cli_journey PROPERTIES PASS_REGULAR_EXPRESSION "round5_cli_journey: OK" RUN_SERIAL TRUE TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
```

Notes:
- The docs.* journey tests were in the "build-independent Python checks" set that the core-only test presets exclude
  (`^(governance|docs)\.`); they keep the docs. prefix, so that exclusion still applies, but they now need
  mg_core_tests built. If a docs-only CTest run (research/doc slots run `-R "^(governance|docs)\."`) must work without
  a build, that holds for every converted docs.* test already; no change here.
- Use the NAME form the allowlist check accepts for one program behind two tests (a pattern, as the contract allows,
  or two calls; mg_r7_converted_test declares the program, so a second call with the same PROGRAM would define it
  twice: use the pattern or list only the first name).
- The record's `regenerate` field still names the old Python command (it is part of the pinned oracle); see the open
  question in the report.

## 5. tests/r6/end_user_paths/honesty-reasons.json

- `python-checks` programs: remove `mcp_end_to_end.py`, `mcp_interactive_check.py`, `pianoroll_drums_oracle.py`,
  `pianoroll_keyboard_oracle.py`, `round5_cli_journey.py`, `round5_journey_oracles.py`.
- `cmake-scripts` programs: add `mcp_adversarial_fixture.cmake` (before `mcp_catalog_test.cmake`).
- The five C++ programs run as `mg_core_tests <program>` and are covered by the existing `test-runners` entry
  (`mg_core_tests.exe`); no new entry.

## 6. tools/repo_check/checks/no_python_tooling.cpp

Remove these entries from the pending list (lines 150-158 of the slot's copy):
`"tests/scripts/mcp_adversarial_fixture.py"`, `"tests/scripts/mcp_end_to_end.py"`,
`"tests/scripts/mcp_interactive_check.py"`, `"tests/scripts/pianoroll_drums_oracle.py"`,
`"tests/scripts/pianoroll_keyboard_oracle.py"`, `"tests/scripts/round5_cli_journey.py"`,
`"tests/scripts/round5_journey_oracles.py"`.

## 7. Files to delete after the mutation runs agree

tests/scripts/pianoroll_drums_oracle.py, pianoroll_keyboard_oracle.py, mcp_adversarial_fixture.py,
mcp_interactive_check.py, mcp_end_to_end.py, round5_journey_oracles.py, round5_cli_journey.py. Then grep for
remaining references (`grep -rn "<stem>.py" tests src include docs specs/641* tools cmake`, pruning out/r6-holdout
first if out/ is searched): known ones are comments in tests/core_standalone/pianoroll_drums_check.cpp and
pianoroll_keyboard_check.cpp naming the Python oracles, and the regenerate text in the journey quickstart
(specs/641-mg-641-round-5-scripted-journeys/quickstart.md is a gated spec: do not edit it; note it in an amendment).

## 8. Mutation runs (before deleting the .py files)

```
cmake -DSTEM=<stem> -DROOT=<slot root> -DBIN=<build>/bin-folder -DPYTHON=<python> -DWORK=<scratch>/<stem>
      -DCORE_TESTS=<build>/mg_core_tests.exe [-DQT_TESTS=...] -DQT_BIN=<Qt bin>
      -P specs/968-mg-968-convert-pianoroll-journey-mcp/evidence/mutation-run.cmake
```

BIN must hold midigenesis_mcp (the relay modes of mcp_buffering_standin start the real server), mg_tool_standin and
midigenesis_ws. Only the mcp_adversarial_fixture run was done during conversion (cmake and Python only):
`mutation run: OK cases=5`, log written.
