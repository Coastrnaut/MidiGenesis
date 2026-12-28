# MG-4831: the only test of the real Windows Credential Manager. No other test may use it (build.tests_off_real_store).
# The clean-up step also runs when the check was killed or timed out, and removes only entries of runs that have ended.
if(MIDIGENESIS_BUILD_QT AND TARGET midigenesis_ws)
    set(_store_dir "${CMAKE_CURRENT_SOURCE_DIR}/qt/real_store")
    mg_test_program(mg_qt_tests windows_real_store_check "${_store_dir}/windows_real_store_check.cpp")
    target_link_libraries(windows_real_store_check PRIVATE mg_core mg_qtsupport Qt6::Core)
    mg_apply_flags(windows_real_store_check)
    add_test(NAME real.windows_credential_store COMMAND ${CMAKE_COMMAND} "-DPROGRAM=$<TARGET_FILE:mg_qt_tests>" -DMODE=check
             "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/real_store" -P "${_store_dir}/run_in_gate_only.cmake")
    add_test(NAME real.windows_credential_store_clean COMMAND ${CMAKE_COMMAND} "-DPROGRAM=$<TARGET_FILE:mg_qt_tests>" -DMODE=clean
             -P "${_store_dir}/run_in_gate_only.cmake")
    set_tests_properties(real.windows_credential_store PROPERTIES FIXTURES_REQUIRED real_windows_store TIMEOUT 120)
    set_tests_properties(real.windows_credential_store_clean PROPERTIES FIXTURES_CLEANUP real_windows_store TIMEOUT 60)
    set_tests_properties(real.windows_credential_store real.windows_credential_store_clean PROPERTIES
        LABELS real_credential_store RESOURCE_LOCK windows-credential-store SKIP_REGULAR_EXPRESSION "SKIPPED: the real Windows key store"
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
