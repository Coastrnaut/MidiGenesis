# `mg_ledger bind` with a ledger name holding double quotes and a percent sign (CTest
# governance.r6_ledger_cpp_bind_quotes). MG-3527's name `Metrics say "unknown" ...` made every start of
# create_new_feature.py fail on Windows (status 0xFFFFFFFF), because the command line cannot protect " or %.
# bind now substitutes them in the description, so the case binds (exit 0, spec.md written) on every platform.
# cmake -P; CMake only.
#
#   -DMG_LEDGER=<exe> -DREPO=<repo> -DSCRATCH=<dir> -DPYTHON=<python for Spec Kit>
cmake_minimum_required(VERSION 3.28)
foreach(_v MG_LEDGER REPO SCRATCH PYTHON)
    if(NOT DEFINED ${_v} OR "${${_v}}" STREQUAL "")
        message(FATAL_ERROR "bind_quotes.cmake: -D${_v}= is required")
    endif()
endforeach()
get_filename_component(MG_LEDGER "${MG_LEDGER}" ABSOLUTE)
file(TO_NATIVE_PATH "${PYTHON}" _py_native)
file(REMOVE_RECURSE "${SCRATCH}")
set(root "${SCRATCH}/root")
file(MAKE_DIRECTORY "${root}/.autonomy" "${root}/.specify/scripts/python")
file(GLOB _spk_py "${REPO}/.specify/scripts/python/*.py")
file(COPY ${_spk_py} DESTINATION "${root}/.specify/scripts/python")
file(COPY "${REPO}/.specify/templates" "${REPO}/.specify/memory" DESTINATION "${root}/.specify")
foreach(f init-options.json integration.json)
    if(EXISTS "${REPO}/.specify/${f}")
        file(COPY_FILE "${REPO}/.specify/${f}" "${root}/.specify/${f}")
    endif()
endforeach()
file(WRITE "${root}/.autonomy/ledger.json" "{\n  \"current\": \"MG-951\",\n  \"features\": [{\"id\": \"MG-951\", \
\"name\": \"Metrics say \\\"unknown\\\" at 100% of a missing input\", \"slug\": \"mg-951-quoted-name\", \
\"spec_path\": \"specs/951-mg-951-quoted-name\", \"state\": \"pending\", \"started_utc\": null}]\n}\n")
execute_process(COMMAND "${CMAKE_COMMAND}" -E env --unset=MG_LEDGER_PATH --unset=MG_PLAN_PATH --unset=SPECIFY_FEATURE
        "MG_PYTHON=${_py_native}" MG_LEDGER_NOW=2026-12-18T00:00:00+00:00
        "${MG_LEDGER}" --root "${root}" bind MG-951
    WORKING_DIRECTORY "${root}" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 300)
set(_failures 0)
if(NOT rc STREQUAL "0")
    message(STATUS "FAIL exit ${rc}, expected 0\n${out}${err}")
    set(_failures 1)
elseif(NOT EXISTS "${root}/specs/951-mg-951-quoted-name/spec.md" OR NOT out MATCHES "bound specs/951-mg-951-quoted-name")
    message(STATUS "FAIL no spec.md or no bound line\n${out}${err}")
    set(_failures 1)
endif()
if(_failures)
    message(FATAL_ERROR "bind_quotes.cmake: failed")
endif()
message(STATUS "bind_quotes.cmake: all cases ok")
