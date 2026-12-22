# MG-2327 (extends MG-121, AC-4) backlog.r8_054.ac04_documented_exit_examples: the exit 4 and exit 6 examples of the
# troubleshooting table (docs/guides/troubleshooting.md) asserted against the real midigenesis executable:
#   validate song.wav (not a Standard MIDI File)   -> 4, [midi.bad_header]
#   batch FILE without "schema": "midigenesis.batch" -> 4, nothing written
#   batch with one failing item (unknown preset)     -> 6, "batch done=1 failed=1" and "item 'bad' failed:"
# and the table rows 4 and 6 still name these examples. Inputs: -DEXE=<midigenesis> -DGUIDE=<troubleshooting.md> -DDIR=<work>.
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${DIR}")
file(MAKE_DIRECTORY "${DIR}")
function(run expected)
    execute_process(COMMAND "${EXE}" ${ARGN} RESULT_VARIABLE status OUTPUT_VARIABLE reply ERROR_VARIABLE err)
    if(NOT status STREQUAL "${expected}")
        message(FATAL_ERROR "midigenesis ${ARGN}: expected exit ${expected}, got ${status}\n${reply}\n${err}")
    endif()
    set(out "${reply}" PARENT_SCOPE)
    set(err "${err}" PARENT_SCOPE)
endfunction()

# Exit 4: validate a file that is not a Standard MIDI File.
file(WRITE "${DIR}/song.wav" "RIFF0000WAVEfmt ")
run(4 validate "${DIR}/song.wav")
if(NOT err MATCHES "midi\\.bad_header")
    message(FATAL_ERROR "validate song.wav does not name midi.bad_header: ${err}")
endif()

# Exit 4: a batch config without the batch schema; nothing is written.
file(WRITE "${DIR}/not-batch.json" "{\"schema\": \"other\", \"items\": [{\"name\": \"x\"}]}")
run(4 batch "${DIR}/not-batch.json" --dir "${DIR}/out4")
if(NOT err MATCHES "not a midigenesis\\.batch config")
    message(FATAL_ERROR "the batch schema refusal is not stated: ${err}")
endif()
file(GLOB _written "${DIR}/out4/*")
if(_written)
    message(FATAL_ERROR "a refused batch wrote files: ${_written}")
endif()

# Exit 6: one batch item fails (unknown preset), the other is written.
file(WRITE "${DIR}/batch.json" "{\"schema\": \"midigenesis.batch\", \"items\": [
  {\"name\": \"ok\", \"preset\": \"progressive_trance\", \"seed\": 1},
  {\"name\": \"bad\", \"preset\": \"nope\", \"seed\": 1}]}")
run(6 batch "${DIR}/batch.json" --dir "${DIR}/out6")
if(NOT out MATCHES "batch done=1 failed=1" OR NOT err MATCHES "item 'bad' failed:")
    message(FATAL_ERROR "the failed batch item is not reported: ${out}\n${err}")
endif()

# The table still names the examples on rows 4 and 6.
file(STRINGS "${GUIDE}" _row4 REGEX "^\\| 4 \\|")
file(STRINGS "${GUIDE}" _row6 REGEX "^\\| 6 \\|")
if(NOT _row4 MATCHES "validate song\\.wav" OR NOT _row4 MATCHES "midigenesis\\.batch")
    message(FATAL_ERROR "the troubleshooting exit 4 row no longer names the asserted examples: ${_row4}")
endif()
if(NOT _row6 MATCHES "batch" OR NOT _row6 MATCHES "failed")
    message(FATAL_ERROR "the troubleshooting exit 6 row no longer names the failed batch item: ${_row6}")
endif()
message(STATUS "documented_exit_examples: OK")
