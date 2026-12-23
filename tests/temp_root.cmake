# MG-4426: each run of a test program has a temporary folder of its own, removed at its end or by its next run
# (tests/support/mg_temp_root.h). Included from tests/CMakeLists.txt.
mg_test_program(mg_core_tests temp_root_probe core_standalone/temp_root_probe.cpp)
mg_apply_flags(temp_root_probe)
set(_mg_temp_root_qt "")
if(MIDIGENESIS_BUILD_QT)
    mg_test_program(mg_qt_tests temp_root_qt_probe qt/temp_root_qt_probe.cpp)
    target_link_libraries(temp_root_qt_probe PRIVATE Qt6::Test Qt6::Core)
    set_target_properties(temp_root_qt_probe PROPERTIES AUTOMOC ON)
    mg_apply_flags(temp_root_qt_probe)
    set(_mg_temp_root_qt "-DQT_RUNNER=$<TARGET_FILE:mg_qt_tests>")
endif()
add_test(NAME core.test_temp_root COMMAND ${CMAKE_COMMAND} "-DRUNNER=$<TARGET_FILE:mg_core_tests>" ${_mg_temp_root_qt}
         "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/temp_root" -P "${CMAKE_CURRENT_SOURCE_DIR}/governance/temp_root_test.cmake")
set_tests_properties(core.test_temp_root PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "test_temp_root: OK"
                     FAIL_REGULAR_EXPRESSION "FAIL ")
