# MG-968 evidence runner: plants the inputs of one converted file into WORK (never into the tree), then runs the
# MG-966 mutation driver on evidence/<STEM>.mutation-cases.txt and writes evidence/<STEM>.mutation-log.txt.
#   cmake -DSTEM=<stem> -DROOT=<repo root> -DBIN=<folder of the built executables (mg_tool_standin, midigenesis_mcp,
#         midigenesis_ws)> -DPYTHON=<python> -DWORK=<scratch dir> [-DCORE_TESTS=<mg_core_tests>] [-DQT_TESTS=<mg_qt_tests>]
#         [-DQT_BIN=<Qt bin folder>] -P specs/968-mg-968-convert-pianoroll-journey-mcp/evidence/mutation-run.cmake
# Planted files are copies of committed inputs with one change each, written at run time under WORK.
cmake_minimum_required(VERSION 3.25)
foreach(_v STEM ROOT WORK PYTHON)
    if(NOT ${_v})
        message(FATAL_ERROR "mutation-run: pass -D${_v}=")
    endif()
endforeach()
set(EVIDENCE "${CMAKE_CURRENT_LIST_DIR}")
if(QT_BIN)
    # Qt runtime for the product programs (the CTest registrations set the same PATH and QT_PLUGIN_PATH).
    set(ENV{PATH} "${QT_BIN};$ENV{PATH}")
    set(ENV{QT_PLUGIN_PATH} "${QT_BIN}/../plugins")
endif()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

# Replaces every occurrence of FROM by TO in FILE; FROM must occur (a planted change that changes nothing is an error).
# The copy is read with CRLF as LF first (a core.autocrlf checkout holds the LF blobs with CRLF), so multi-line FROM
# texts match; both checkers read with universal newlines, so only the planted change differs.
function(plant_replace file from to)
    file(READ "${file}" _t)
    string(REPLACE "\r\n" "\n" _t "${_t}")
    string(FIND "${_t}" "${from}" _at)
    if(_at LESS 0)
        message(FATAL_ERROR "mutation-run: planted text '${from}' not found in ${file}")
    endif()
    string(REPLACE "${from}" "${to}" _t "${_t}")
    file(WRITE "${file}" "${_t}")
endfunction()

# The real `--dump` of a check program (LF line ends), for the planted dumps of the piano-roll oracles.
function(real_dump out program)
    execute_process(COMMAND "${CORE_TESTS}" ${program} --dump RESULT_VARIABLE _rc OUTPUT_VARIABLE _dump)
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "mutation-run: ${program} --dump failed (${_rc})")
    endif()
    string(REPLACE "\r\n" "\n" _dump "${_dump}")
    set(${out} "${_dump}" PARENT_SCOPE)
endfunction()

# <WORK>/<name>.txt = DUMP with FROM replaced by TO (FROM empty: unchanged), and <WORK>/<name>.py, which prints its
# sibling .txt: the old oracle runs it as its check program (`<python> <name>.py --dump`).
function(plant_dump name from to)
    set(_t "${DUMP}")
    if(NOT from STREQUAL "")
        string(FIND "${_t}" "${from}" _at)
        if(_at LESS 0)
            message(FATAL_ERROR "mutation-run: dump line '${from}' not found")
        endif()
        string(REPLACE "${from}" "${to}" _t "${_t}")
    endif()
    file(WRITE "${WORK}/${name}.txt" "${_t}")
    file(WRITE "${WORK}/${name}.py"
         "import sys\nsys.stdout.buffer.write(open(sys.argv[0][:-3] + \".txt\", \"rb\").read())\n")
endfunction()

if(STEM STREQUAL "pianoroll_drums_oracle")
    real_dump(DUMP pianoroll_drums_check)
    plant_dump(prd_good "" "")
    plant_dump(prd_label "\n36\tBass Drum 1\tBass Drum 1\t0\n" "\n36\tBass Drum 1\tBass Drum One\t0\n")
    plant_dump(prd_name "\n38\tAcoustic Snare\tAcoustic Snare\t0\n" "\n38\tAcoustic Snar\tAcoustic Snare\t0\n")
    plant_dump(prd_flag "\n31\t\tNote 31\t1\n" "\n31\t\tNote 31\t0\n")
    plant_dump(prd_malformed "\n40\tElectric Snare\tElectric Snare\t0\n" "\n40\tElectric Snare\tElectric Snare\n")
    plant_dump(prd_note "\n41\tLow Floor Tom\tLow Floor Tom\t0\n" "\n4x\tLow Floor Tom\tLow Floor Tom\t0\n")
    plant_dump(prd_missing "\n127\t\tNote 127\t0\n" "\n")
endif()

if(STEM STREQUAL "pianoroll_keyboard_oracle")
    real_dump(DUMP pianoroll_keyboard_check)
    plant_dump(prk_good "" "")
    plant_dump(prk_label "\n61 C4 C#4 1\n" "\n61 C4 Db4 1\n")
    plant_dump(prk_black_c3 "\n61 C3 C#3 1\n" "\n61 C3 C#3 0\n")
    plant_dump(prk_black_c4 "\n66 C4 F#4 1\n" "\n66 C4 F#4 0\n")
    plant_dump(prk_black_c5 "\n70 C5 A#5 1\n" "\n70 C5 A#5 0\n")
    plant_dump(prk_malformed "\n60 C4 C4 0\n" "\n60 C4 C4\n")
    plant_dump(prk_pitch "\n62 C4 D4 0\n" "\n6x C4 D4 0\n")
    plant_dump(prk_blackint "\n64 C4 E4 0\n" "\n64 C4 E4 z\n")
    plant_dump(prk_convention "\n65 C4 F4 0\n" "\n65 C9 F4 0\n")
    plant_dump(prk_missing "\n100 C4 E7 0\n" "\n")
endif()

if(STEM STREQUAL "mcp_adversarial_fixture")
    # The old generator writes tests/fixtures/mcp/fuzz/adversarial.jsonl under its working folder.
    file(MAKE_DIRECTORY "${WORK}/afx_old" "${WORK}/afx_run" "${WORK}/afx_empty")
    execute_process(COMMAND "${PYTHON}" -I "${ROOT}/tests/scripts/mcp_adversarial_fixture.py"
                    WORKING_DIRECTORY "${WORK}/afx_old" RESULT_VARIABLE _rc OUTPUT_QUIET)
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "mutation-run: old generator failed (${_rc})")
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DOUT=${WORK}/afx_dev/adversarial.jsonl"
                            -P "${ROOT}/tests/scripts/mcp_adversarial_fixture.cmake" RESULT_VARIABLE _rc ERROR_QUIET)
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "mutation-run: new generator failed (${_rc})")
    endif()
    # A root whose committed fixture copy differs by one byte.
    set(_p "${WORK}/afx_planted/tests/fixtures/mcp/fuzz/adversarial.jsonl")
    file(MAKE_DIRECTORY "${WORK}/afx_planted/tests/fixtures/mcp/fuzz")
    file(COPY_FILE "${ROOT}/tests/fixtures/mcp/fuzz/adversarial.jsonl" "${_p}")
    plant_replace("${_p}" "\"limit zero\"" "\"limit zerO\"")
endif()

if(STEM STREQUAL "mcp_end_to_end")
    # The old host imports tests/r6/runner/tmpclean.py from its own path; its mutate_copy copy lives in this root.
    file(MAKE_DIRECTORY "${WORK}/e2e_root/tests/scripts" "${WORK}/e2e_root/tests/r6/runner")
    file(COPY_FILE "${ROOT}/tests/r6/runner/tmpclean.py" "${WORK}/e2e_root/tests/r6/runner/tmpclean.py")
endif()

if(STEM STREQUAL "round5_journey_oracles")
    # Planted roots: a copy of the old checker (it finds the oracles from its own path) and the six oracles.
    set(_o "tests/fixtures/round5_journeys/oracles")
    function(plant_rjo name)
        set(_r "${WORK}/${name}")
        file(MAKE_DIRECTORY "${_r}/tests/scripts" "${_r}/${_o}")
        file(COPY_FILE "${ROOT}/tests/scripts/round5_journey_oracles.py" "${_r}/tests/scripts/round5_journey_oracles.py")
        file(GLOB _files "${ROOT}/${_o}/*.json")
        foreach(_f IN LISTS _files)
            get_filename_component(_n "${_f}" NAME)
            file(COPY_FILE "${_f}" "${_r}/${_o}/${_n}")
        endforeach()
    endfunction()
    foreach(_n rjo_ok rjo_canonical rjo_header rjo_steps rjo_surface rjo_privacy rjo_missing rjo_album rjo_load rjo_extra)
        plant_rjo(${_n})
    endforeach()
    set(_song "${_o}/song_claude_mock.json")
    plant_replace("${WORK}/rjo_canonical/${_song}" "\n  \"mock\": true,\n" "\n  \"mock\":  true,\n")      # layout only
    plant_replace("${WORK}/rjo_header/${_song}" "\"counts_as_real\": false" "\"counts_as_real\": true")
    plant_replace("${WORK}/rjo_steps/${_song}" "\"n\": 2," "\"n\": 7,")
    plant_replace("${WORK}/rjo_surface/${_song}" "\"surface\": \"planner\"" "\"surface\": \"network\"")
    plant_replace("${WORK}/rjo_privacy/${_song}" "\"prompt\": \"plan.system v2\""
                  "\"prompt\": \"C:/Users/someone/plan.mgl\"")
    file(REMOVE "${WORK}/rjo_missing/${_o}/cli_album_process.json")
    plant_replace("${WORK}/rjo_album/${_o}/cli_album_process.json" "\"01-ignition.mid\": \"d65aa23c"
                  "\"01-ignition.mid\": \"e65aa23c")
    file(WRITE "${WORK}/rjo_load/${_o}/song_local_refused_repair.json" "not json\n")
    file(COPY_FILE "${WORK}/rjo_extra/${_song}" "${WORK}/rjo_extra/${_o}/unknown_journey.json")
endif()

if(STEM STREQUAL "round5_cli_journey")
    # Planted fixture folders: <name>/round5_journeys/oracles beside <name>/album (the journey reads FIXTURES/../album).
    function(plant_cj name)
        set(_r "${WORK}/${name}")
        file(MAKE_DIRECTORY "${_r}/round5_journeys/oracles")
        file(COPY "${ROOT}/tests/fixtures/album" DESTINATION "${_r}")
        file(COPY_FILE "${ROOT}/tests/fixtures/round5_journeys/oracles/cli_album_process.json"
             "${_r}/round5_journeys/oracles/cli_album_process.json")
    endfunction()
    foreach(_n cj_ok cj_changed cj_missing cj_notjson)
        plant_cj(${_n})
    endforeach()
    plant_replace("${WORK}/cj_changed/round5_journeys/oracles/cli_album_process.json" "\"rules\": 8," "\"rules\": 9,")
    file(REMOVE "${WORK}/cj_missing/round5_journeys/oracles/cli_album_process.json")
    file(WRITE "${WORK}/cj_notjson/round5_journeys/oracles/cli_album_process.json" "not json\n")
endif()

execute_process(COMMAND "${CMAKE_COMMAND}" -DMODE=run "-DCASES=${EVIDENCE}/${STEM}.mutation-cases.txt"
                        "-DLOG=${EVIDENCE}/${STEM}.mutation-log.txt" "-DWORK=${WORK}" "-DSRC=${ROOT}" "-DBIN=${BIN}"
                        "-DPYTHON=${PYTHON}" "-DCORE_TESTS=${CORE_TESTS}" "-DQT_TESTS=${QT_TESTS}" -DTIMEOUT=900
                        -P "${ROOT}/tests/harness/mutation_driver.cmake"
                RESULT_VARIABLE _rc)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "mutation-run ${STEM}: driver failed (${_rc})")
endif()
