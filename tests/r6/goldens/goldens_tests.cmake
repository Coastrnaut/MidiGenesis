# MG-651 (R6-249) stable goldens: the single registration block for the governance.r6_* golden checks (RP-170 P1-P5).
# Included once from tests/CMakeLists.txt; self-contained so the per-area test list split can move it as one block.
# All checks are offline, python -I, read the repository and planted temporary copies only.
find_package(Python3 3.10 COMPONENTS Interpreter)
if(Python3_EXECUTABLE)
    set(_mg651_dir "${CMAKE_CURRENT_LIST_DIR}")
    foreach(_mg651_case IN ITEMS mcp_interop_structural update_goldens_report pin_manifest repin_cause model_ref_single_source)
        if(_mg651_case STREQUAL "update_goldens_report")
            set(_mg651_script "${_mg651_dir}/test_update_goldens.py")
        else()
            set(_mg651_script "${_mg651_dir}/test_${_mg651_case}.py")
        endif()
        add_test(NAME governance.r6_${_mg651_case}
                 COMMAND ${Python3_EXECUTABLE} -I "${_mg651_script}" --cmake "${CMAKE_COMMAND}"
                 WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
        set_tests_properties(governance.r6_${_mg651_case} PROPERTIES
            PASS_REGULAR_EXPRESSION "governance.r6_${_mg651_case}: OK" TIMEOUT 600 LABELS "governance;r6")
    endforeach()
endif()
