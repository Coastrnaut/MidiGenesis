# End-to-end determinism of `midigenesis generate` (owner decision 97, phase 2 wave 1): the retired docs/samples
# regeneration check proved that a fixed preset and seed give the same MIDI bytes; this keeps that proof without
# committed sample files. Two runs with the same preset, form and seed must give the same sha256; another seed must
# give different bytes (so the comparison is not of a constant output).
# Usage: cmake -DEXE=<midigenesis> -DWORK=<scratch dir> -P generate_seed_determinism.cmake
cmake_minimum_required(VERSION 3.25)
if(NOT EXE OR NOT WORK)
    message(FATAL_ERROR "EXE and WORK are required")
endif()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
foreach(_run IN ITEMS a:302 b:302 c:303)
    string(REPLACE ":" ";" _parts "${_run}")
    list(GET _parts 0 _name)
    list(GET _parts 1 _seed)
    execute_process(COMMAND "${EXE}" generate --preset cool_jazz --form a1:8,a2:8 --seed ${_seed}
                            --title "Cool jazz sketch" --out "${WORK}/${_name}.mid"
                    RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
    if(NOT _rc EQUAL 0 OR NOT EXISTS "${WORK}/${_name}.mid")
        message(FATAL_ERROR "midigenesis generate (seed ${_seed}) exited ${_rc}: ${_out}${_err}")
    endif()
    file(SHA256 "${WORK}/${_name}.mid" _sha_${_name})
endforeach()
if(NOT _sha_a STREQUAL _sha_b)
    message(FATAL_ERROR "same preset and seed gave different bytes: ${_sha_a} vs ${_sha_b}")
endif()
if(_sha_a STREQUAL _sha_c)
    message(FATAL_ERROR "seeds 302 and 303 gave the same bytes ${_sha_a}")
endif()
message(STATUS "generate seed determinism: ok (${_sha_a})")
