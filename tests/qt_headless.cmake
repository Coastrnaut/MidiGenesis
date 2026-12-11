# Headless direct runs of the Qt test runners (chore test-binaries-headless). Included from tests/CMakeLists.txt.
# A Qt runner (mg_qt_tests, mg_studio_tests) run from a plain shell picks the offscreen platform and the configured Qt
# plugins folder and reports a fatal Qt error on stderr instead of a dialog (tests/support/mg_headless.h, called by the
# runner main before any program builds its application object).
# governance.qt_tests_headless: the Qt-free driver qt_headless_check (mg_core_tests) runs both runners with no QT_*
# variables and no Qt folder on PATH except the Qt bin folder appended last (DLL loading), on a private desktop: the
# trivial probes headless_probe_gui / headless_probe_widgets (default platform must be offscreen, an explicit platform
# is respected, a missing platform plugin prints FATAL and exits non-zero), both --list and two QtTest programs with the
# list-only -functions argument. Every run must exit by itself within 30 s without a visible window.
if(MIDIGENESIS_BUILD_QT AND WIN32)
    mg_test_program(mg_qt_tests headless_probe_gui qt_headless/headless_probe_gui.cpp)
    target_link_libraries(headless_probe_gui PRIVATE Qt6::Gui)
    mg_apply_flags(headless_probe_gui)
    mg_test_program(mg_studio_tests headless_probe_widgets qt_headless/headless_probe_widgets.cpp)
    target_link_libraries(headless_probe_widgets PRIVATE Qt6::Widgets)
    mg_apply_flags(headless_probe_widgets)
    mg_test_program(mg_core_tests qt_headless_check qt_headless/qt_headless_check.cpp)
    target_link_libraries(qt_headless_check PRIVATE user32)
    mg_apply_flags(qt_headless_check)
    add_test(NAME governance.qt_tests_headless
        COMMAND mg_core_tests qt_headless_check --qt-bin "${MG_QT_BIN_DIR}" --work "${CMAKE_CURRENT_BINARY_DIR}/qt_headless"
                --qt-runner $<TARGET_FILE:mg_qt_tests> --studio-runner $<TARGET_FILE:mg_studio_tests>
                --qtest $<TARGET_FILE:mg_qt_tests> test_workspace_sqlite
                --qtest $<TARGET_FILE:mg_studio_tests> test_consent_dialog)
    set_tests_properties(governance.qt_tests_headless PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "qt_headless_check: OK")
elseif(MIDIGENESIS_BUILD_QT)
    # MAC-R8-010: registered off Windows as well, as the other Windows-only tests are, so the CTest registry lists it and
    # governance.r8_dispositions finds its row; tests/windows_only.cmake then disables it with its reason (label
    # windows_only). The command never runs; it fails if it ever does.
    add_test(NAME governance.qt_tests_headless COMMAND "${CMAKE_COMMAND}" -E false)
endif()
