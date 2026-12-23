# MG-4303, MG-4338 to MG-4342: private marks are real. Every test here is named private.* and has the label "private".
# Contract of the tests and their planted faults: specs/4303-mg-4303-private-marks/contracts/route-tests.md.

function(mg_private_test name program case)
    add_test(NAME ${name} COMMAND mg_core_tests ${program} ${case})
    set_tests_properties(${name} PROPERTIES PASS_REGULAR_EXPRESSION "${program} ${case}: OK" LABELS "private" TIMEOUT 120)
endfunction()

mg_test_program(mg_core_tests private_marks_check core_standalone/private_marks_check.cpp)
target_link_libraries(private_marks_check PRIVATE mg_core)
mg_apply_flags(private_marks_check)
foreach(_case life damage old history actors rebuild)
    mg_private_test(private.marks.${_case} private_marks_check ${_case})
endforeach()
