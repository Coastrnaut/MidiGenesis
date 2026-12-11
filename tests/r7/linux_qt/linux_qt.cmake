# Round 7 group L3 (MG-989..MG-991): Linux Qt services and hosts. Included from tests/CMakeLists.txt, so
# CMAKE_CURRENT_SOURCE_DIR is tests/. Programs run in the mg_qt_tests runner; Qt runs offscreen.
if(MIDIGENESIS_BUILD_QT)
    set(_mg_r7lq_env "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")

    # MG-989: credential-store seam (mock keyring everywhere; real Secret Service only on Linux when reachable).
    mg_test_program(mg_qt_tests test_r7_credential_store r7/linux_qt/test_r7_credential_store.cpp)
    target_link_libraries(test_r7_credential_store PRIVATE mg_core mg_qtsupport Qt6::Test Qt6::Core)
    set_target_properties(test_r7_credential_store PROPERTIES AUTOMOC ON)
    mg_apply_flags(test_r7_credential_store)
    add_test(NAME qt.r7_credential_store COMMAND mg_qt_tests test_r7_credential_store)
    set_tests_properties(qt.r7_credential_store PROPERTIES ENVIRONMENT "${_mg_r7lq_env}" TIMEOUT 300)

    # MG-989: transcript-cipher seam and the Linux audit refusal (real SQLite workspace file).
    mg_test_program(mg_qt_tests test_r7_transcript_cipher_linux r7/linux_qt/test_r7_transcript_cipher_linux.cpp)
    target_link_libraries(test_r7_transcript_cipher_linux PRIVATE mg_core mg_qtsupport mg_workspace_qt Qt6::Test Qt6::Core)
    set_target_properties(test_r7_transcript_cipher_linux PROPERTIES AUTOMOC ON)
    mg_apply_flags(test_r7_transcript_cipher_linux)
    add_test(NAME qt.r7_transcript_cipher_linux COMMAND mg_qt_tests test_r7_transcript_cipher_linux)
    set_tests_properties(qt.r7_transcript_cipher_linux PROPERTIES ENVIRONMENT "${_mg_r7lq_env}" TIMEOUT 300)

    # MG-990: project lock, optional library loaders, sandbox and native MIDI on the host platform.
    mg_test_program(mg_qt_tests test_r7_linux_services r7/linux_qt/test_r7_linux_services.cpp)
    target_link_libraries(test_r7_linux_services PRIVATE mg_core mg_qtsupport mg_workspace_qt Qt6::Test Qt6::Core)
    set_target_properties(test_r7_linux_services PROPERTIES AUTOMOC ON)
    mg_apply_flags(test_r7_linux_services)
    add_test(NAME qt.r7_linux_services COMMAND mg_qt_tests test_r7_linux_services)
    set_tests_properties(qt.r7_linux_services PROPERTIES ENVIRONMENT "${_mg_r7lq_env}" TIMEOUT 300)

    # MG-991: the studio window opens and closes offscreen in both shells (studio runner; isolated paths, mock devices).
    if(TARGET mg_gui)
        mg_test_program(mg_studio_tests test_r7_linux_offscreen r7/linux_qt/test_r7_linux_offscreen.cpp)
        target_link_libraries(test_r7_linux_offscreen PRIVATE mg_core mg_gui Qt6::Test Qt6::Core Qt6::Widgets Qt6::Network)
        set_target_properties(test_r7_linux_offscreen PROPERTIES AUTOMOC ON)
        mg_apply_flags(test_r7_linux_offscreen)
        add_test(NAME gui.r7_linux_offscreen COMMAND mg_studio_tests test_r7_linux_offscreen)
        set_tests_properties(gui.r7_linux_offscreen PROPERTIES ENVIRONMENT "${_mg_r7lq_env}" TIMEOUT 300 RESOURCE_LOCK qt-offscreen)
    endif()
endif()

# MG-991: pinned Windows outputs of the studio hosts and the MGL command line, one cross-platform catalog pin, and the
# Linux-only host checks (cmake -P script; the exit code is the verdict).
if(TARGET midigenesis AND TARGET midigenesis_ws AND TARGET midigenesis_studio_core AND TARGET midigenesis_mcp)
    add_test(NAME cli.r7_linux_hosts
        COMMAND ${CMAKE_COMMAND} "-DMG=$<TARGET_FILE:midigenesis>" "-DWS=$<TARGET_FILE:midigenesis_ws>"
                "-DCORE=$<TARGET_FILE:midigenesis_studio_core>" "-DMCP=$<TARGET_FILE:midigenesis_mcp>"
                "-DPINS=${CMAKE_CURRENT_SOURCE_DIR}/r7/linux_qt/host-pins.txt" "-DFIXTURES=${MG_FIXTURE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r7_linux_hosts" -P "${CMAKE_CURRENT_SOURCE_DIR}/r7/linux_qt/linux_hosts.cmake")
    set_tests_properties(cli.r7_linux_hosts PROPERTIES TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
