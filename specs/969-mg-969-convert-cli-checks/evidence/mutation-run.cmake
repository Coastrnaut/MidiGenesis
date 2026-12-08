# MG-969 evidence runner: plants the inputs of one converted CLI check into WORK (never into the tree), then runs the
# MG-966 mutation driver on evidence/<STEM>.mutation-cases.txt and writes evidence/<STEM>.mutation-log.txt.
#   cmake -DSTEM=<stem> -DROOT=<repo root> -DBIN=<folder of the built executables> -DPYTHON=<python> -DWORK=<scratch dir>
#         [-DCORE_TESTS=<mg_core_tests>] [-DQT_TESTS=<mg_qt_tests>] [-DQT_BIN=<Qt bin folder>]
#         -P specs/969-mg-969-convert-cli-checks/evidence/mutation-run.cmake
# BIN must hold midigenesis, mg_cli_mutant and (Qt trees) midigenesis_ws and midigenesis_ws_mcp; copy them out of an
# active slot or gate build first (never run binaries from a build another job is writing). The old Python checks run
# with the .py files still present (before the removal commit).
cmake_minimum_required(VERSION 3.25)
foreach(_v STEM ROOT WORK PYTHON BIN)
    if(NOT ${_v})
        message(FATAL_ERROR "mutation-run: pass -D${_v}=")
    endif()
endforeach()
set(EVIDENCE "${CMAKE_CURRENT_LIST_DIR}")
if(QT_BIN)
    # Qt runtime for midigenesis_ws (the CTest registrations set the same PATH and QT_PLUGIN_PATH).
    set(ENV{PATH} "${QT_BIN};$ENV{PATH}")
    set(ENV{QT_PLUGIN_PATH} "${QT_BIN}/../plugins")
endif()
if(CMAKE_HOST_WIN32)
    set(_exe ".exe")
else()
    set(_exe "")
endif()
set(CLI "${BIN}/midigenesis${_exe}")
set(MUTANT "${BIN}/mg_cli_mutant${_exe}")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

function(run_or_fail what)
    execute_process(COMMAND ${ARGN} WORKING_DIRECTORY "${WORK}" RESULT_VARIABLE _rc OUTPUT_QUIET ERROR_VARIABLE _err)
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "mutation-run: ${what} failed (${_rc}): ${_err}")
    endif()
endfunction()

if(STEM STREQUAL "midi_info")
    # The three metre songs exactly as cli.generate_profile_metre_<preset> writes them (seed 5).
    foreach(_p jazz_waltz celtic_jig synthwave)
        run_or_fail("generate ${_p}" "${CLI}" generate --preset ${_p} --seed 5 --out "${WORK}/metre_${_p}.mid")
    endforeach()
    # A truncated copy: generated through the stand-in, which cuts the written file to half its size.
    run_or_fail("truncated song" "${CMAKE_COMMAND}" -E env "MG_MUTANT_REAL=${CLI}" "MG_MUTANT=truncate=${WORK}/metre_trunc.mid"
                "${MUTANT}" generate --preset jazz_waltz --seed 5 --out "${WORK}/metre_trunc.mid")
    file(SIZE "${WORK}/metre_trunc.mid" _st)
    file(SIZE "${WORK}/metre_jazz_waltz.mid" _sf)
    math(EXPR _half "${_sf} / 2")
    if(NOT _st EQUAL _half)
        message(FATAL_ERROR "mutation-run: metre_trunc.mid has ${_st} bytes, expected ${_half}")
    endif()
    file(WRITE "${WORK}/metre_short.mid" "MThd")
endif()

if(STEM STREQUAL "analyze_all_check")
    # The cli_song fixture of cli.generate, and planted registry copies (count, baseline_count, first id; not JSON).
    file(MAKE_DIRECTORY "${WORK}/aa")
    run_or_fail("generate ref" "${CLI}" generate --preset progressive_trance --tempo 128 --key D:minor --seed 2026
                --out "${WORK}/aa/ref.mid" --project "${WORK}/aa/ref.mgproj")
    file(READ "${ROOT}/docs/metrics/metric-registry.json" _j)
    string(JSON _count GET "${_j}" count)
    math(EXPR _count "${_count} + 1")
    string(JSON _o SET "${_j}" count ${_count})
    file(WRITE "${WORK}/reg_count.json" "${_o}")
    string(JSON _base GET "${_j}" baseline_count)
    math(EXPR _base "${_base} + 1")
    string(JSON _o SET "${_j}" baseline_count ${_base})
    file(WRITE "${WORK}/reg_base.json" "${_o}")
    string(JSON _o SET "${_j}" metrics 0 id "\"planted.renamed_metric\"")
    file(WRITE "${WORK}/reg_id.json" "${_o}")
    file(WRITE "${WORK}/reg_bad.json" "not json\n")
endif()

if(STEM STREQUAL "r6_export_report_check")
    # Golden copies: the first item removed; counts.velocities changed. The committed golden is never written.
    file(READ "${ROOT}/tests/fixtures/r6_export/planted.export_report.json" _g)
    string(JSON _o REMOVE "${_g}" items 0)
    file(WRITE "${WORK}/golden_cut.json" "${_o}")
    string(JSON _v GET "${_g}" counts velocities)
    math(EXPR _v "${_v} + 4")
    string(JSON _o SET "${_g}" counts velocities ${_v})
    file(WRITE "${WORK}/golden_field.json" "${_o}")
endif()

# adherence_cli_check, cli_option_check, r6_version_json_check, compose_cli_check, album_cli_check: no planted files;
# their defects come from mg_cli_mutant and from the cases' own work folders.

execute_process(COMMAND "${CMAKE_COMMAND}" -DMODE=run "-DCASES=${EVIDENCE}/${STEM}.mutation-cases.txt"
                        "-DLOG=${EVIDENCE}/${STEM}.mutation-log.txt" "-DWORK=${WORK}" "-DSRC=${ROOT}" "-DBIN=${BIN}"
                        "-DPYTHON=${PYTHON}" "-DCORE_TESTS=${CORE_TESTS}" "-DQT_TESTS=${QT_TESTS}" -DTIMEOUT=900
                        -P "${ROOT}/tests/harness/mutation_driver.cmake"
                RESULT_VARIABLE _rc)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "mutation-run ${STEM}: driver failed (${_rc})")
endif()
