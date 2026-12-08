# MG-754 (R6-244): the evidence pack's generated studio CLI reference
# (docs/lab/engineering/rounds/round6/evidence-release/cli.md, `evidence.py cli-reference`).
# Included by tests/r6/experiments.cmake (inside the Python3_FOUND block; CMAKE_CURRENT_SOURCE_DIR is tests/).
# The generator reads the shipped `midigenesis_ws studio --help --json`; without that program (Qt-free core build) the
# deterministic test prints "skip: ..." and the completeness check compares only the used commands. Offline, 0 USD.
if(TARGET midigenesis_ws)
    set(_mg754_ws "$<TARGET_FILE:midigenesis_ws>")
else()
    set(_mg754_ws none)
endif()
foreach(_mg754_mode IN ITEMS complete deterministic)
    if(_mg754_mode STREQUAL "complete")
        set(_mg754_cmd check)
    else()
        set(_mg754_cmd deterministic)
    endif()
    add_test(NAME governance.r6_cli_reference_${_mg754_mode}
             COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/experiments/evidence.py" cli-reference
                     ${_mg754_cmd} --program "${_mg754_ws}" --root "${PROJECT_SOURCE_DIR}")
    set_tests_properties(governance.r6_cli_reference_${_mg754_mode} PROPERTIES LABELS governance TIMEOUT 300
                         PASS_REGULAR_EXPRESSION "r6_cli_reference_${_mg754_mode}: OK")
    if(_mg754_mode STREQUAL "complete")
        set_property(TEST governance.r6_cli_reference_complete APPEND PROPERTY LABELS generated-staleness)  # cmake/regen_generated.cmake
    endif()
endforeach()
