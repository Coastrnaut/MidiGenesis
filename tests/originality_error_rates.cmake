# MG-3807: approved references and the error rates of the originality screen, measured on planted synthetic pairs
# (tests/core_standalone/originality_error_rates_check.cpp). Included from tests/CMakeLists.txt.
mg_test_program(mg_core_tests originality_error_rates_check core_standalone/originality_error_rates_check.cpp)
target_link_libraries(originality_error_rates_check PRIVATE mg_core)
mg_apply_flags(originality_error_rates_check)
function(mg_error_rates_test name case)
    add_test(NAME ${name} COMMAND mg_core_tests originality_error_rates_check ${case} ${ARGN})
    set_tests_properties(${name} PROPERTIES PASS_REGULAR_EXPRESSION "originality_error_rates_check ${case}: OK" TIMEOUT 300)
endfunction()
mg_error_rates_test(backlog.r8_360.ac03_approved_reference_provenance provenance)
mg_error_rates_test(backlog.r8_360.ac05_false_hits_and_misses rates)
mg_error_rates_test(backlog.r8_360.ac06_error_rates_with_detector_version outputs "${CMAKE_CURRENT_BINARY_DIR}/originality_error_rates_work")
