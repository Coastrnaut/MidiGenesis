# MG-969 registration plan

The slot agent applies these edits. The conversion sources and evidence are already written. Test names, pass
patterns, TIMEOUTs, DEPENDS, FIXTURES_REQUIRED, RUN_SERIAL and ENVIRONMENT stay as they were. Only the COMMAND and the
guard change: the `Python3_EXECUTABLE` part of each guard goes, and any Qt part stays. After editing any CMake file,
re-run `cmake --preset ...` (CMAKE_SUPPRESS_REGENERATION is ON). Make one commit per conversion, in the task order
T008..T016. Each commit carries its honesty-reasons.json edit (honesty-reasons.plan.md), its pending-list removal
(section 11), its .py deletion (section 12) and its mutation log (section 13).

All eight programs run as `mg_core_tests <program> ...`. They drive midigenesis, midigenesis_ws or midigenesis_ws_mcp
as processes only and include no product header. That is why SUBJECT_HEADERS, ALLOW_INCLUDES and ALLOW_LINKS are empty
below. SUBJECT_LIBS names the code each check exercises through its process, for the allowlist record.

## 0. tests/cli/CMakeLists.txt: the mg_cli_mutant stand-in (first, in the T008 commit)

Add this near the top of the file, outside every `if()`, so that every mutation case and Qt tree can use it. It
follows the mg_tool_standin block in tests/harness/harness.cmake lines 27-30:

```cmake
# MG-969 mutation stand-in: forwards to the real CLI named by MG_MUTANT_REAL and plants one output defect (MG_MUTANT).
# Used only by specs/969-mg-969-convert-cli-checks/evidence/*.mutation-cases.txt; no CTest test runs it.
add_executable(mg_cli_mutant "${PROJECT_SOURCE_DIR}/tests/scripts/standins/cli_mutant.cpp")
set_target_properties(mg_cli_mutant PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
target_link_libraries(mg_cli_mutant PRIVATE mg_test_harness)
mg_apply_flags(mg_cli_mutant)
```

The stand-in needs mg_test_harness and mg_apply_flags. Both are available here: tests/CMakeLists.txt includes
harness/harness.cmake at line 10 and cli/CMakeLists.txt at line 41.

## 1. tests/cli/CMakeLists.txt: cli.generate_profile_metre_<preset>_check (T008, midi_info)

Old text (lines 40-54):

```cmake
if(Python3_EXECUTABLE)
  foreach(_pm "jazz_waltz|3/4" "celtic_jig|6/8" "synthwave|4/4")
    string(REPLACE "|" ";" _pml "${_pm}")
    list(GET _pml 0 _pp)
    list(GET _pml 1 _pmeter)
    add_test(NAME cli.generate_profile_metre_${_pp}
        COMMAND ${CMAKE_COMMAND} -E chdir "${CMAKE_CURRENT_BINARY_DIR}" ${CMAKE_COMMAND} -E env --
                $<TARGET_FILE:midigenesis> generate --preset ${_pp} --seed 5 --out "${CMAKE_CURRENT_BINARY_DIR}/metre_${_pp}.mid")
    add_test(NAME cli.generate_profile_metre_${_pp}_check
        COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/midi_info.py" "${CMAKE_CURRENT_BINARY_DIR}/metre_${_pp}.mid")
    set_tests_properties(cli.generate_profile_metre_${_pp}_check PROPERTIES DEPENDS cli.generate_profile_metre_${_pp}
        PASS_REGULAR_EXPRESSION "timesig=${_pmeter}")
  endforeach()
endif()
```

Note: tests/cli/CMakeLists.txt, tests/qt/CMakeLists.txt (and with it workspace_cli.cmake), tests/playback/CMakeLists.txt,
brief_adherence.cmake and revision_route.cmake are all pulled in by include() from tests/CMakeLists.txt, so
CMAKE_CURRENT_SOURCE_DIR is tests/ in every one of them. The old `${CMAKE_CURRENT_SOURCE_DIR}/scripts/...` paths and the
new ones below name tests/scripts/.

New text:

```cmake
mg_r7_converted_test(
    NAME cli.generate_profile_metre_*_check
    PROGRAM midi_info RUNNER mg_core_tests
    SOURCES "${PROJECT_SOURCE_DIR}/tests/scripts/midi_info.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS mg_core
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/scripts/midi_info.py)
foreach(_pm "jazz_waltz|3/4" "celtic_jig|6/8" "synthwave|4/4")
  string(REPLACE "|" ";" _pml "${_pm}")
  list(GET _pml 0 _pp)
  list(GET _pml 1 _pmeter)
  add_test(NAME cli.generate_profile_metre_${_pp}
      COMMAND ${CMAKE_COMMAND} -E chdir "${CMAKE_CURRENT_BINARY_DIR}" ${CMAKE_COMMAND} -E env --
              $<TARGET_FILE:midigenesis> generate --preset ${_pp} --seed 5 --out "${CMAKE_CURRENT_BINARY_DIR}/metre_${_pp}.mid")
  add_test(NAME cli.generate_profile_metre_${_pp}_check
      COMMAND mg_core_tests midi_info "${CMAKE_CURRENT_BINARY_DIR}/metre_${_pp}.mid")
  set_tests_properties(cli.generate_profile_metre_${_pp}_check PROPERTIES DEPENDS cli.generate_profile_metre_${_pp}
      PASS_REGULAR_EXPRESSION "timesig=${_pmeter}")
endforeach()
```

Removing the guard means the three generate tests now also run where Python3 is missing. They are plain midigenesis
exit-code tests, so the extra runs are harmless. NAME is a pattern with no spaces and no ')'. If the allowlist check
rejects `*` in the middle of a name, use `cli.generate_profile_metre_jazz_waltz_check` (the first name), as MG-968
section 4 did.

## 2. tests/cli/CMakeLists.txt: cli.analyze_all_metrics (T010)

Old text (lines 75-79):

```cmake
if(Python3_EXECUTABLE)
  add_test(NAME cli.analyze_all_metrics COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/analyze_all_check.py"
           $<TARGET_FILE:midigenesis> "${MG_CLI_OUT}/ref.mgproj" "${PROJECT_SOURCE_DIR}/docs/metrics/metric-registry.json")
  set_tests_properties(cli.analyze_all_metrics PROPERTIES FIXTURES_REQUIRED cli_song PASS_REGULAR_EXPRESSION "analyze_all_check: OK metrics=[0-9]+")
endif()
```

New text:

```cmake
mg_r7_converted_test(
    NAME cli.analyze_all_metrics
    PROGRAM analyze_all_check RUNNER mg_core_tests
    SOURCES "${PROJECT_SOURCE_DIR}/tests/scripts/analyze_all_check.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS mg_core
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/scripts/analyze_all_check.py)
add_test(NAME cli.analyze_all_metrics COMMAND mg_core_tests analyze_all_check
         $<TARGET_FILE:midigenesis> "${MG_CLI_OUT}/ref.mgproj" "${PROJECT_SOURCE_DIR}/docs/metrics/metric-registry.json")
set_tests_properties(cli.analyze_all_metrics PROPERTIES FIXTURES_REQUIRED cli_song PASS_REGULAR_EXPRESSION "analyze_all_check: OK metrics=[0-9]+" TIMEOUT 300)
```

The old registration had no TIMEOUT, so the ctest default of 1500 s applied. The program limits its own midigenesis
call to 300 s, the same as the old per-call limit. The test-level TIMEOUT 300 is optional; leave it out to keep the
registration byte-identical apart from the command.

## 3. tests/cli/CMakeLists.txt: cli.r6_export_report (T011)

Old text (lines 85-90):

```cmake
if(Python3_EXECUTABLE)
  add_test(NAME cli.r6_export_report COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/r6_export_report_check.py"
           $<TARGET_FILE:midigenesis> "${MG_FIXTURE_DIR}/r6_export/planted.mgproj" "${MG_FIXTURE_DIR}/r6_export/planted.export_report.json"
           "${CMAKE_CURRENT_BINARY_DIR}/r6_export_report")
  set_tests_properties(cli.r6_export_report PROPERTIES PASS_REGULAR_EXPRESSION "r6_export_report_check: OK items=[0-9]+")
endif()
```

New text:

```cmake
mg_r7_converted_test(
    NAME cli.r6_export_report
    PROGRAM r6_export_report_check RUNNER mg_core_tests
    SOURCES "${PROJECT_SOURCE_DIR}/tests/scripts/r6_export_report_check.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS mg_core
    ALLOW_INCLUDES
    ALLOW_LINKS
    FIXTURES "${MG_FIXTURE_DIR}/r6_export"
    OLD_HARNESS tests/scripts/r6_export_report_check.py)
add_test(NAME cli.r6_export_report COMMAND mg_core_tests r6_export_report_check
         $<TARGET_FILE:midigenesis> "${MG_FIXTURE_DIR}/r6_export/planted.mgproj" "${MG_FIXTURE_DIR}/r6_export/planted.export_report.json"
         "${CMAKE_CURRENT_BINARY_DIR}/r6_export_report")
set_tests_properties(cli.r6_export_report PROPERTIES PASS_REGULAR_EXPRESSION "r6_export_report_check: OK items=[0-9]+")
```

`--write-golden` is still supported and is never used by CTest. The golden's hashes are pinned in fixture-pins.txt.

## 4. tests/brief_adherence.cmake: cli.adherence (T012)

Old text (lines 12-17):

```cmake
if(Python3_EXECUTABLE)
    add_test(NAME cli.adherence
        COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/adherence_cli_check.py"
                $<TARGET_FILE:midigenesis> "${CMAKE_CURRENT_BINARY_DIR}/adherence_cli")
    set_tests_properties(cli.adherence PROPERTIES PASS_REGULAR_EXPRESSION "adherence_cli_check: OK" TIMEOUT 300)
endif()
```

New text:

```cmake
mg_r7_converted_test(
    NAME cli.adherence
    PROGRAM adherence_cli_check RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/scripts/adherence_cli_check.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS mg_core
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/scripts/adherence_cli_check.py)
add_test(NAME cli.adherence
    COMMAND mg_core_tests adherence_cli_check
            $<TARGET_FILE:midigenesis> "${CMAKE_CURRENT_BINARY_DIR}/adherence_cli")
set_tests_properties(cli.adherence PROPERTIES PASS_REGULAR_EXPRESSION "adherence_cli_check: OK" TIMEOUT 300)
```

This file is included only from tests/CMakeLists.txt (line 161), so CMAKE_CURRENT_SOURCE_DIR is tests/. The core preset
does not include it, so the core-only tree is not affected.

## 5. tests/cli/CMakeLists.txt and tests/workspace_cli.cmake: the four cli_option tests (T013)

There is one program behind four test names, so declare it once and only in tests/cli. A second
mg_r7_converted_test with PROGRAM cli_option_check would declare the program twice.

tests/cli/CMakeLists.txt, old text (lines 760-772):

```cmake
if(Python3_EXECUTABLE)
    foreach(_case needs-value unknown)
        string(REPLACE "-" "_" _case_id "${_case}")
        if(_case STREQUAL "needs-value")
            set(_name cli.option_needs_value)
        else()
            set(_name cli.unknown_option)
        endif()
        add_test(NAME ${_name}
            COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/cli_option_check.py" legacy ${_case}
                    $<TARGET_FILE:midigenesis> "${CMAKE_CURRENT_BINARY_DIR}/cli_option_${_case_id}")
        set_tests_properties(${_name} PROPERTIES PASS_REGULAR_EXPRESSION "cli_option_check: OK" TIMEOUT 600)
    endforeach()
endif()
```

New text:

```cmake
# One program for cli.option_needs_value, cli.unknown_option and workspace.cli_option_{needs_value,unknown}
# (tests/workspace_cli.cmake).
mg_r7_converted_test(
    NAME *option*
    PROGRAM cli_option_check RUNNER mg_core_tests
    SOURCES "${PROJECT_SOURCE_DIR}/tests/scripts/cli_option_check.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS mg_core mg_ws_cli
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/scripts/cli_option_check.py)
foreach(_case needs-value unknown)
    string(REPLACE "-" "_" _case_id "${_case}")
    if(_case STREQUAL "needs-value")
        set(_name cli.option_needs_value)
    else()
        set(_name cli.unknown_option)
    endif()
    add_test(NAME ${_name}
        COMMAND mg_core_tests cli_option_check legacy ${_case}
                $<TARGET_FILE:midigenesis> "${CMAKE_CURRENT_BINARY_DIR}/cli_option_${_case_id}")
    set_tests_properties(${_name} PROPERTIES PASS_REGULAR_EXPRESSION "cli_option_check: OK" TIMEOUT 600)
endforeach()
```

NAME: the brief requires a label or pattern with no ')' and no spaces. `*option*` matches the four names
(cli.option_needs_value, cli.unknown_option, workspace.cli_option_needs_value, workspace.cli_option_unknown). If the
allowlist check needs a name with a literal prefix, use `cli.option_needs_value` (the first name) instead, as MG-968
section 4 notes. The ws case-table rows of the C++ program refer to src/cli_ws/ws_cli.h. That header is not included;
it is named only as the subject, which is why mg_ws_cli is listed and SUBJECT_HEADERS stays empty.

tests/workspace_cli.cmake, old text (lines 40-52):

```cmake
if(Python3_EXECUTABLE)
    # Research bug audit RP-178 F6-01/F6-02 (+F2-03): every midigenesis_ws command (library and album verbs included)
    # has an option table; a value option without a value and an unknown or misspelled option exit 2 naming the option,
    # nothing is created or exported and the workspace stays byte-identical.
    foreach(_case needs-value unknown)
        string(REPLACE "-" "_" _case_id "${_case}")
        add_test(NAME workspace.cli_option_${_case_id}
            COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/cli_option_check.py" ws ${_case}
                    $<TARGET_FILE:midigenesis_ws> "${CMAKE_CURRENT_BINARY_DIR}/ws_cli_option_${_case_id}")
        set_tests_properties(workspace.cli_option_${_case_id} PROPERTIES PASS_REGULAR_EXPRESSION "cli_option_check: OK" TIMEOUT 600
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
endif()
```

New text (no mg_r7_converted_test here; the program is declared in tests/cli):

```cmake
# Research bug audit RP-178 F6-01/F6-02 (+F2-03): every midigenesis_ws command (library and album verbs included)
# has an option table; a value option without a value and an unknown or misspelled option exit 2 naming the option,
# nothing is created or exported and the workspace stays byte-identical. Program cli_option_check is declared in
# tests/cli/CMakeLists.txt (MG-969).
foreach(_case needs-value unknown)
    string(REPLACE "-" "_" _case_id "${_case}")
    add_test(NAME workspace.cli_option_${_case_id}
        COMMAND mg_core_tests cli_option_check ws ${_case}
                $<TARGET_FILE:midigenesis_ws> "${CMAKE_CURRENT_BINARY_DIR}/ws_cli_option_${_case_id}")
    set_tests_properties(workspace.cli_option_${_case_id} PROPERTIES PASS_REGULAR_EXPRESSION "cli_option_check: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endforeach()
```

tests/workspace_cli.cmake is included from tests/qt/CMakeLists.txt, so it only runs in Qt trees. That is the Qt part
of the guard, and it stays. tests/qt is included at line 30 and tests/cli at line 41, so the two workspace add_test calls come before the
mg_r7_converted_test call. Order does not matter to ctest. If the allowlist check resolves NAME at the call, check the
configure output.

## 6. tests/playback/CMakeLists.txt: cli.r6_version_json (T014)

Old text (lines 92-110): the whole `if(Python3_EXECUTABLE) ... endif()` block around cli.r6_version_json.

New text:

```cmake
set(_mg_r6vj_args $<TARGET_FILE:midigenesis> "${CMAKE_COMMAND}" "${PROJECT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/r6_version_json")
if(MIDIGENESIS_BUILD_QT)
    list(APPEND _mg_r6vj_args $<TARGET_FILE:midigenesis_ws> $<TARGET_FILE:midigenesis_ws_mcp>)
endif()
mg_r7_converted_test(
    NAME cli.r6_version_json
    PROGRAM r6_version_json_check RUNNER mg_core_tests
    SOURCES "${PROJECT_SOURCE_DIR}/tests/scripts/r6_version_json_check.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS mg_core
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/scripts/r6_version_json_check.py)
add_test(NAME cli.r6_version_json
    COMMAND mg_core_tests r6_version_json_check ${_mg_r6vj_args})
set_tests_properties(cli.r6_version_json PROPERTIES PASS_REGULAR_EXPRESSION "r6_version_json_check: OK" TIMEOUT 300)
find_package(Git QUIET)
if(MIDIGENESIS_BUILD_QT)
    set_tests_properties(cli.r6_version_json PROPERTIES
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
if(GIT_EXECUTABLE)
    set_property(TEST cli.r6_version_json APPEND PROPERTY ENVIRONMENT "MG_GIT=${GIT_EXECUTABLE}")
endif()
```

The program limits each child call to 120 s, as the old script did. Without MG_GIT it searches PATH, the same
fallback as before.

## 7. tests/revision_route.cmake: workspace.ws_compose_cli (T015)

Old guard `if(MIDIGENESIS_BUILD_QT AND Python3_EXECUTABLE)` (lines 13-19). New text:

```cmake
if(MIDIGENESIS_BUILD_QT)
    mg_r7_converted_test(
        NAME workspace.ws_compose_cli
        PROGRAM compose_cli_check RUNNER mg_core_tests
        SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/scripts/compose_cli_check.cpp"
        SUBJECT_HEADERS
        SUBJECT_LIBS mg_ws_cli mg_workspace_qt
        ALLOW_INCLUDES
        ALLOW_LINKS
        OLD_HARNESS tests/scripts/compose_cli_check.py)
    add_test(NAME workspace.ws_compose_cli
        COMMAND mg_core_tests compose_cli_check
                $<TARGET_FILE:midigenesis_ws> "${CMAKE_CURRENT_BINARY_DIR}/ws_compose_cli")
    set_tests_properties(workspace.ws_compose_cli PROPERTIES PASS_REGULAR_EXPRESSION "compose_cli_check: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
```

## 8. tests/workspace_cli.cmake: workspace.album_cli (T016)

Old text (lines 27-34): the `if(Python3_EXECUTABLE)` block holding the add_test that runs album_cli_check.py and its
set_tests_properties. The guard is Python3 only, so remove the if/endif pair; the file already runs only in Qt trees
(included from tests/qt). New text (unindented):

```cmake
    # MG-629: album layer through the real midigenesis_ws and SQLite store (set, add-track, sequence, check, export).
    mg_r7_converted_test(
        NAME workspace.album_cli
        PROGRAM album_cli_check RUNNER mg_core_tests
        SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/scripts/album_cli_check.cpp"
        SUBJECT_HEADERS
        SUBJECT_LIBS mg_ws_cli mg_workspace_qt
        ALLOW_INCLUDES
        ALLOW_LINKS
        FIXTURES "${MG_FIXTURE_DIR}/album"
        OLD_HARNESS tests/scripts/album_cli_check.py)
    add_test(NAME workspace.album_cli
        COMMAND mg_core_tests album_cli_check
                $<TARGET_FILE:midigenesis_ws> "${MG_FIXTURE_DIR}/album" "${CMAKE_CURRENT_BINARY_DIR}/album_cli_process")
    set_tests_properties(workspace.album_cli PROPERTIES PASS_REGULAR_EXPRESSION "album_cli_check: OK" RUN_SERIAL TRUE
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
```

CMAKE_CURRENT_SOURCE_DIR is tests/ here (include chain, see section 1). workspace.round5_cli_journey
(MG-968) also uses `${MG_FIXTURE_DIR}/album` as a FIXTURES entry. A shared fixture folder is allowed.

## 9. mg_unittest_parallel.py removal (T009)

There is no registration change. The two comment rewordings (tests/CMakeLists.txt lines 192-193 and
tests/journeys/r6/journeys.cmake line 77) are given in mg_unittest_parallel.removal-proof.txt. Record part (b) there
after the Release configure.

## 10. tests/r6/end_user_paths/honesty-reasons.json

Follow honesty-reasons.plan.md. midi-info changes from a `programs` key to a `match` key. Seven keys leave the
`python-checks` entry, one per conversion commit. The other six programs are covered by `test-runners`
(mg_core_tests.exe), so they need no new entry.

## 11. tools/repo_check/checks/no_python_tooling.cpp

Remove these nine entries from the MG-869c pending list (lines 151-162 of the slot's copy), each in the commit of its
conversion (mg_unittest_parallel.py in T009):
`"tests/scripts/adherence_cli_check.py"`, `"tests/scripts/album_cli_check.py"`, `"tests/scripts/analyze_all_check.py"`,
`"tests/scripts/cli_option_check.py"`, `"tests/scripts/compose_cli_check.py"`, `"tests/scripts/mg_unittest_parallel.py"`,
`"tests/scripts/midi_info.py"`, `"tests/scripts/r6_export_report_check.py"`, `"tests/scripts/r6_version_json_check.py"`.

Two self-test expectations must be retargeted in the T012 (adherence) commit:
- Line 392 (`resolved`) expects `RESOLVED tests/scripts/adherence_cli_check.py (MG-869c (port))`. The fixture tree
  lacks that file, so the entry reports RESOLVED. Once the entry is removed, the line no longer prints and the
  self-test fails. Retarget it to an entry that is still in the list and absent from the fixture tree. Check which
  entries MG-967 and MG-968 have removed by then. Candidates: `tests/r6/process/planted.py`, then
  `tests/scripts/test_workspace_fault_oracle.py`. Keep the expected text in the same form:
  `RESOLVED <file> (MG-869c (port))`.
- Line 390 (`pending-869c`) expects ws_cli_check.py to be PENDING. MG-969 does not touch that file, but MG-967 removes
  it. Whichever feature removes the last pending entry must replace both expectations, and the kPending869c entry
  itself, with a fixture-local temporary entry or drop them. Coordinate this with MG-967 and MG-968 on the branch.
  MG-969 changes only line 392.

The self-test's allowed-places count line (`13 files, 12 allowed, 1 pending`) depends only on the fixture tree, so it
does not change.

## 12. Files to delete (each in its conversion commit, after its mutation run agrees)

tests/scripts/midi_info.py, analyze_all_check.py, r6_export_report_check.py, adherence_cli_check.py,
cli_option_check.py, r6_version_json_check.py, compose_cli_check.py, album_cli_check.py, and mg_unittest_parallel.py
(T009, no replacement).

Then search for remaining references with
`git grep -n "<stem>.py" -- tests src include cmake tools docs/user specs/969*`. Use git grep, so the untracked out/ folders are
never walked. Comments in tests/ that name a deleted script are reworded in the same commit. Gated specs/ folders and
research-owned files under docs/lab are not edited. That includes docs/lab/eng-support/tools/rp172_run.py and
rp172_trace.py; list them in the T019 message to research instead.

## 13. Mutation runs (before deleting each .py)

```
cmake -DSTEM=<stem> -DROOT=<slot root> -DBIN=<copied bin folder> -DPYTHON=<python> -DWORK=<scratch>/<stem>
      -DCORE_TESTS=<copied mg_core_tests.exe> [-DQT_BIN=<Qt bin>]
      -P specs/969-mg-969-convert-cli-checks/evidence/mutation-run.cmake
```

Stems: midi_info, analyze_all_check, r6_export_report_check, adherence_cli_check, cli_option_check,
r6_version_json_check, compose_cli_check, album_cli_check. BIN must hold midigenesis and mg_cli_mutant, plus
midigenesis_ws and midigenesis_ws_mcp for cli_option (ws cases), r6_version_json (Qt tree), compose and album. Pass
QT_BIN for those runs. Copy every binary out of the slot build first; never run them from the build folder. Each run
writes evidence/<stem>.mutation-log.txt. A run passes when every baseline passes on both sides and every mutation case
is detected on both sides. None of the runs were done during conversion, because the helper was not allowed to build
or run binaries.
