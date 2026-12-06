# MG-296: builds the reference audiovisual package + visual feed of a generated piece with the CLI only
# (core-only build), for the independent timestamp alignment oracle and the opt-in real projectM run.
# cmake -DCLI=<midigenesis> -DWORK=<dir> [-DFPS=30] -P av_package_test.cmake
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
if(NOT DEFINED FPS)
    set(FPS 30)
endif()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
execute_process(COMMAND "${CLI}" generate --preset synthwave --seed 296 --form "intro:4,verse:8,chorus:8,outro:4"
                        --out "${WORK}/piece.mid" --project "${WORK}/piece.mgproj"
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "generate failed (${_rc}):\n${_out}\n${_err}")
endif()
execute_process(COMMAND "${CLI}" av "${WORK}/piece.mgproj" --dir "${WORK}" --name pkg --fps ${FPS}
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "av failed (${_rc}):\n${_out}\n${_err}")
endif()
foreach(_f av_manifest.json composition.mid preview.wav visual_events.json visual_feed.json)
    if(NOT EXISTS "${WORK}/pkg/${_f}")
        message(FATAL_ERROR "missing ${_f}")
    endif()
endforeach()
message("${_out}")
