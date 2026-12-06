# MG-295: a refused production MIDI export exits with the expected code and error and writes nothing.
# cmake -DCLI=<midigenesis> -DWORK=<dir with piece.mgproj> -DARGS=a|b -DEXPECT_EXIT=N -DEXPECT_ERR=regex -P midi_export_negative.cmake
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
string(REPLACE "|" ";" _args "${ARGS}")
string(MD5 _tag "${ARGS}")
set(_dir "${WORK}/neg-${_tag}")
file(REMOVE_RECURSE "${_dir}")
file(MAKE_DIRECTORY "${_dir}")
execute_process(COMMAND "${CLI}" midi-export "${WORK}/piece.mgproj" --dir "${_dir}" --name neg ${_args}
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
if(NOT _rc EQUAL EXPECT_EXIT)
    message(FATAL_ERROR "expected exit ${EXPECT_EXIT}, got ${_rc}:\n${_out}\n${_err}")
endif()
if(NOT _err MATCHES "${EXPECT_ERR}")
    message(FATAL_ERROR "stderr does not match ${EXPECT_ERR}:\n${_err}")
endif()
file(GLOB _left "${_dir}/*")
if(_left)
    message(FATAL_ERROR "refused export left files behind: ${_left}")
endif()
message("midi_export_negative: OK ${_err}")
