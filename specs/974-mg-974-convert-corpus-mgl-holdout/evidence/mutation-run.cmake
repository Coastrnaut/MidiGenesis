# MG-974 evidence runner: plants the inputs of one converted harness family into WORK (never into the tree), then runs
# the MG-966 mutation driver on evidence/<STEM>.mutation-cases.txt and writes evidence/<STEM>.mutation-log.txt.
#   cmake -DSTEM=<stem> -DROOT=<repo root> -DBIN=<folder of the built executables> -DPYTHON=<python> -DWORK=<scratch dir>
#         -DCORE_TESTS=<mg_core_tests> -P specs/974-mg-974-convert-corpus-mgl-holdout/evidence/mutation-run.cmake
# BIN holds midigenesis, midigenesis_studio_core, mg_evidence and mg_cli_mutant copied out of the slot build (never run
# binaries from a build another job is writing). The old Python tests run with the .py files still present (before the
# removal commit). Mirrors: an old assertion whose input is a tracked file reaches both sides through a mirrored copy of
# the needed subtree under WORK (both sides take that copy as their repository root, spec Edge Cases); tracked files
# are never edited. Never the sealed holdout: the holdout families use the synthetic stand-in only.
cmake_minimum_required(VERSION 3.25)
foreach(_v STEM ROOT WORK PYTHON BIN CORE_TESTS)
    if(NOT ${_v})
        message(FATAL_ERROR "mutation-run: pass -D${_v}=")
    endif()
endforeach()
set(EVIDENCE "${CMAKE_CURRENT_LIST_DIR}")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

function(run_or_fail what)
    execute_process(COMMAND ${ARGN} WORKING_DIRECTORY "${WORK}" RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "mutation-run: ${what} failed (${_rc}): ${_out} ${_err}")
    endif()
endfunction()

# Copies repository-relative files into a mirror.
function(mirror_files dst)
    foreach(_rel IN LISTS ARGN)
        get_filename_component(_d "${dst}/${_rel}" DIRECTORY)
        file(MAKE_DIRECTORY "${_d}")
        file(COPY_FILE "${ROOT}/${_rel}" "${dst}/${_rel}")
    endforeach()
endfunction()

# The top-level scripts/experiments/*.py (corpus.py imports freeze.py beside it).
function(mirror_experiments dst)
    file(GLOB _py RELATIVE "${ROOT}" "${ROOT}/scripts/experiments/*.py")
    mirror_files("${dst}" ${_py})
endfunction()

if(STEM STREQUAL "critique_stored")
    # A synthetic MG-642 song source (S1 plan text, S4 facts, S5a critique with one unmatched cited id, S5b critic diff)
    # and a census naming it plus one run_meta source; the manifest is written by the old builder in each mirror.
    set(_crit_files tests/r6/corpus/critique_stored/test_critique_stored_corpus.py
                    tests/r6/corpus/critique_stored/stored_subset.py
                    tests/r6/corpus/critique_stored/stored_builder.cpp
                    tests/r6/corpus/critique_stored/stored_builder.h
                    tests/governance/r7/corpus_single_reader_test.cmake)
    foreach(_m base manifest coverage planted offline)
        set(_r "${WORK}/crit-${_m}")
        mirror_files("${_r}" ${_crit_files})
        mirror_experiments("${_r}")
        file(WRITE "${_r}/scripts/experiments/corpus_sources.json"
             "{\n \"schema\": \"midigenesis.r6.corpus_sources.v1\",\n \"sources\": [\n  {\"id\": \"fx-song\", \"kind\": \"mg642_song\", \"path\": \"ev/MG-642/fx-song\", \"date\": \"2026-12-03\"},\n  {\"id\": \"fx-meta\", \"kind\": \"run_meta\", \"path\": \"ev/MG-286/fx-meta.json\", \"provider\": \"claude\", \"date\": \"2026-12-01\"}\n ],\n \"scan_roots\": [],\n \"default_output_caps\": {}\n}\n")
        set(_s "${_r}/ev/MG-642/fx-song")
        file(WRITE "${_r}/ev/MG-286/fx-meta.json" "{\"cells\": 0}\n")
        file(WRITE "${_s}/preflight.json"
             "{\"stages\": [{\"key\": \"S1\", \"lane\": \"claude\", \"title\": \"Plan\"}, {\"key\": \"S4\", \"lane\": \"offline\", \"title\": \"Guard facts\"}, {\"key\": \"S5a\", \"lane\": \"claude\", \"title\": \"Critique\"}, {\"key\": \"S5b\", \"lane\": \"qwen\", \"title\": \"Critic diff\"}], \"claude_model\": \"claude-fixture-model\", \"qwen_model\": \"local-fixture-model\"}\n")
        file(WRITE "${_s}/summary.json" "{\"campaign_id\": \"fx-campaign\"}\n")
        file(WRITE "${_s}/stages/S1.json" "MGL 1\nTEMPO 90\nSECTION A 2 BARS { TYPE verse }\n")
        file(WRITE "${_s}/stages/S4.json"
             "{\"facts\": [{\"text\": \"bar 3 melody leaves the key\", \"flagged\": true}, {\"text\": \"bass doubles the melody\", \"flagged\": false}, {\"text\": \"tempo 90\", \"flagged\": false}]}\n")
        if(_m STREQUAL "planted")
            # planted-inv: the S4 fact list is empty, so every item carries an empty fact list
            file(WRITE "${_s}/stages/S4.json" "{\"facts\": []}\n")
        endif()
        file(WRITE "${_s}/stages/S5a.json"
             "{\"text\": \"{\\\"findings\\\": [{\\\"claim\\\": \\\"bar 3 is out of key\\\", \\\"facts\\\": [\\\"F1\\\", \\\"F9\\\"]}, {\\\"claim\\\": \\\"the bass doubles\\\", \\\"facts\\\": [\\\"F2\\\"]}, {\\\"claim\\\": \\\"no fact cited\\\"}]}\"}\n")
        file(WRITE "${_s}/stages/S5b.json"
             "{\"changes\": [{\"op\": \"transpose\", \"evidence\": [\"F1\"]}, {\"op\": \"thin\", \"evidence\": [\"F3\", \"F2\"]}]}\n")
        file(WRITE "${_r}/docs/lab/engineering/rounds/round6/results/corpus-census.json"
             "{\n \"schema\": \"midigenesis.r6.corpus_census.v1\",\n \"sources\": {\n  \"fx-meta\": {\"kind\": \"run_meta\"},\n  \"fx-song\": {\"kind\": \"mg642_song\"}\n }\n}\n")
        file(MAKE_DIRECTORY "${_r}/tests/r6/critique/stored")
        run_or_fail("manifest ${_m}" "${PYTHON}" -I "${_r}/tests/r6/corpus/critique_stored/stored_subset.py" write)
    endforeach()
    # manifest-inv: the first item's item_sha256 changed after the write (the manifest no longer matches its source).
    set(_mf "${WORK}/crit-manifest/tests/r6/critique/stored/manifest.json")
    file(READ "${_mf}" _t)
    string(REGEX REPLACE "\"item_sha256\": \"[0-9a-f]+\"" "\"item_sha256\": \"0000000000000000000000000000000000000000000000000000000000000000\"" _t "${_t}")
    file(WRITE "${_mf}" "${_t}")
    # coverage-inv: a new stage record after the write, neither selected nor listed.
    file(WRITE "${WORK}/crit-coverage/ev/MG-642/fx-song/stages/S6.json" "{\"ranked\": []}\n")
    # offline-inv: both builders gain a network client (the old one imports urllib.request, the new one includes winsock).
    set(_ob "${WORK}/crit-offline/tests/r6/corpus/critique_stored")
    file(READ "${_ob}/stored_subset.py" _t)
    file(WRITE "${_ob}/stored_subset.py" "import urllib.request\n${_t}")
    file(READ "${_ob}/stored_builder.cpp" _t)
    file(WRITE "${_ob}/stored_builder.cpp" "#include <winsock2.h>\n${_t}")
endif()

execute_process(COMMAND "${CMAKE_COMMAND}" -DMODE=run "-DCASES=${EVIDENCE}/${STEM}.mutation-cases.txt"
                        "-DLOG=${EVIDENCE}/${STEM}.mutation-log.txt" "-DWORK=${WORK}" "-DSRC=${ROOT}" "-DBIN=${BIN}"
                        "-DPYTHON=${PYTHON}" "-DCORE_TESTS=${CORE_TESTS}" -DTIMEOUT=900
                        -P "${ROOT}/tests/harness/mutation_driver.cmake"
                RESULT_VARIABLE _rc)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "mutation-run ${STEM}: driver failed (${_rc})")
endif()
