# MG-826 (R6-090): Paper v2 evidence pack assembly (`evidence.py release assemble|check`) on a planted pipeline root
# (E81, E82 run on the slot binaries as the planted evidence build; E86 a not_run contrast member of C01-R1); offline,
# never of record. Included by tests/r6/experiments.cmake (inside the Python3_FOUND block; CMAKE_CURRENT_SOURCE_DIR is
# tests/). Tests: governance.r6_release_complete, governance.r6_release_verify, governance.r6_release_reuse.
# MG-955: with mg_evidence and midigenesis_ws built, each case runs once per tool (evidence.py and `mg_evidence release`,
# --evidence) on its own planted root.
foreach(_mg826 IN ITEMS complete verify reuse)
    add_test(NAME governance.r6_release_${_mg826} COMMAND ${Python3_EXECUTABLE} -I
             "${CMAKE_CURRENT_SOURCE_DIR}/r6/release/test_release.py" ${_mg826} ${_mg_r6x_bins} ${_mg_r6x_evidence})
    set_tests_properties(governance.r6_release_${_mg826} PROPERTIES LABELS governance
                         PASS_REGULAR_EXPRESSION "r6_release_${_mg826}: OK" TIMEOUT 900)
endforeach()
