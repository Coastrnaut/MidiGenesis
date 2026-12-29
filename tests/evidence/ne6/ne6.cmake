# MG-1150 NE6' pair driver tests (contracts/ne6-cli.md CTest table), label ne6. Each case uses its own temporary folder
# under the build tree, the mock adapter and no key file. ne6.reserve_last_2u runs the block start, refusal and the
# two-driver race on one applied MG-1079 journal (amendment 003).
add_executable(mg_ne6_cell_stub "${CMAKE_CURRENT_LIST_DIR}/cell_stub.cpp")
target_link_libraries(mg_ne6_cell_stub PRIVATE mg_core)
# The driver sources are compiled into the test directly (mg_core only): linking mg_evidence_lib would put
# tools/ledger on the include path, whose process.h hides the CRT <process.h> that <thread> needs on MSVC.
set(_ne6_src "${PROJECT_SOURCE_DIR}/tools/evidence/ne6")
add_executable(mg_ne6_test "${CMAKE_CURRENT_LIST_DIR}/ne6_test.cpp" "${_ne6_src}/order.cpp" "${_ne6_src}/params.cpp"
                           "${_ne6_src}/workspace.cpp" "${_ne6_src}/driver.cpp")
target_link_libraries(mg_ne6_test PRIVATE mg_core)
target_compile_features(mg_ne6_test PRIVATE cxx_std_20)
add_dependencies(mg_ne6_test mg_evidence mg_ne6_cell_stub)
foreach(case order_resume block_kinds cell_workspace guards no_second_journal)
    add_test(NAME ne6.${case}
             COMMAND mg_ne6_test ${case} --exe "$<TARGET_FILE:mg_evidence>" --stub "$<TARGET_FILE:mg_ne6_cell_stub>"
                     --fixtures "${CMAKE_CURRENT_LIST_DIR}/fixtures" --work "${CMAKE_BINARY_DIR}/evidence/ne6/${case}"
                     --repo "${PROJECT_SOURCE_DIR}")
    set_tests_properties(ne6.${case} PROPERTIES LABELS ne6 TIMEOUT 900 PASS_REGULAR_EXPRESSION "ne6_test ${case}: OK")
endforeach()
# ne6.reserve_last_2u in five parts, so that the gate can run it: four of the 20 races each, in a folder of its own; the first
# part also starts one block and refuses two. Together they are the 20 repetitions of the contract.
foreach(_ne6_part 1 2 3 4 5)
    math(EXPR _ne6_first "(${_ne6_part} - 1) * 4")
    set(_ne6_name ne6.reserve_last_2u)
    if(_ne6_part GREATER 1)
        string(APPEND _ne6_name ".part${_ne6_part}")
    endif()
    add_test(NAME ${_ne6_name}
             COMMAND mg_ne6_test reserve_last_2u --exe "$<TARGET_FILE:mg_evidence>" --stub "$<TARGET_FILE:mg_ne6_cell_stub>"
                     --fixtures "${CMAKE_CURRENT_LIST_DIR}/fixtures"
                     --work "${CMAKE_BINARY_DIR}/evidence/ne6/reserve_last_2u_${_ne6_part}"
                     --repo "${PROJECT_SOURCE_DIR}" --race-first ${_ne6_first} --race-count 4)
    set_tests_properties(${_ne6_name} PROPERTIES LABELS ne6 TIMEOUT 900
                         PASS_REGULAR_EXPRESSION "ne6_test reserve_last_2u: OK")
endforeach()
# MG-1151: ne6.kill_restart_hold (the cases that need no MG-1079 journal; contracts/ne6-restart.md). Skipped (exit 77)
# during a quiet window; a skip is never a pass.
add_test(NAME ne6.kill_restart_hold
         COMMAND mg_ne6_test kill_restart_hold --exe "$<TARGET_FILE:mg_evidence>" --stub "$<TARGET_FILE:mg_ne6_cell_stub>"
                 --fixtures "${CMAKE_CURRENT_LIST_DIR}/fixtures" --work "${CMAKE_BINARY_DIR}/evidence/ne6/kill_restart_hold"
                 --repo "${PROJECT_SOURCE_DIR}")
set_tests_properties(ne6.kill_restart_hold PROPERTIES LABELS ne6 TIMEOUT 900 SKIP_RETURN_CODE 77
                     PASS_REGULAR_EXPRESSION "ne6_test kill_restart_hold: OK")
