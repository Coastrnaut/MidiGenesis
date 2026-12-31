# Batch plan item 281 (MG-856): release tools in portable C++. scripts/{qt_attribution,check_package,sbom,distribution_check}.py
# and their harnesses tests/scripts/test_{qt_attribution,sbom,distribution_check}.py became the mg_repo_check
# subcommands qt-attribution, check-package, sbom and distribution plus cmake/qt_attribution.cmake (run at install by
# install(CODE)) and cmake/check_package.cmake (ZIP and clean-PATH launches); the test names are kept. Parity record
# tests/repo_check/parity/r6-281.json (full table in .autonomy/evidence/MG-856/parity.md).

# OD-3 Qt attribution page generator/check (harness cases), the check-package planted cases, the live install rule
# (no Python, cmake/qt_attribution.cmake) and the guide-named programs the package check requires.
mg_add_repo_check(NAME governance.qt_attribution CHECK qt-attribution ARGS --self-test
    PASS_REGULAR_EXPRESSION "qt-attribution self-test: OK")
# MG-133 SPDX 2.3 SBOM: mapped trees, NOASSERTION holds, forbidden assets, required SPDX fields, repository mode,
# foreign license text in source, deterministic output.
mg_add_repo_check(NAME governance.sbom CHECK sbom ARGS --self-test PASS_REGULAR_EXPRESSION "sbom self-test: OK")
# MG-299 distribution claims: the live register, notices and review plus one planted defect per rule.
mg_add_repo_check(NAME governance.distribution CHECK distribution ARGS --self-test
    PASS_REGULAR_EXPRESSION "distribution self-test: OK")
# MG-1738 (CAP-0271 AC-2): the FluidSynth and SoundFont claims cite primary licence sources; the same self-test (live
# register plus the planted licence-source cases) under its acceptance name.
mg_add_repo_check(NAME backlog.cap_0271.ac02_licence_register_primary_sources CHECK distribution ARGS --self-test
    PASS_REGULAR_EXPRESSION "distribution self-test: OK")

# Stand-in for the shipped programs in the clean-PATH launch path (standard C++, static runtime so it starts from a
# package bin folder whose runtime DLLs are synthetic).
add_executable(mg_package_standin "${CMAKE_CURRENT_SOURCE_DIR}/repo_check/drivers/package_standin.cpp")
mg_apply_flags(mg_package_standin)
set_property(TARGET mg_package_standin PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
# Install-time attribution, package check and SBOM with Python removed from PATH, byte-identical to the golden outputs of
# the former Python tools; ZIP and launch paths with the stand-in.
add_test(NAME governance.r6_install_without_python
    COMMAND ${CMAKE_COMMAND}
        "-DMG_ROOT=${PROJECT_SOURCE_DIR}"
        "-DMG_TOOL=$<TARGET_FILE:mg_repo_check>"
        "-DMG_STANDIN=$<TARGET_FILE:mg_package_standin>"
        "-DMG_WORK=${CMAKE_BINARY_DIR}/repo_check/governance.r6_install_without_python"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/repo_check/drivers/r6-281-install-without-python.cmake")
set_tests_properties(governance.r6_install_without_python PROPERTIES PASS_REGULAR_EXPRESSION "install without python: OK"
    TIMEOUT 300)
# MG-1734 (CAP-0270 AC-5): the packaged CLI --version and studio window start from the zip, with no Qt build tools
# reachable and a loader error reported, proved on a planted package with the stand-in (the real start is the gate's
# zip-check step and the Linux and macOS CI package smokes).
add_test(NAME backlog.cap_0270.ac05_packaged_start_smoke
    COMMAND ${CMAKE_COMMAND}
        "-DMG_ROOT=${PROJECT_SOURCE_DIR}"
        "-DMG_TOOL=$<TARGET_FILE:mg_repo_check>"
        "-DMG_STANDIN=$<TARGET_FILE:mg_package_standin>"
        "-DMG_WORK=${CMAKE_BINARY_DIR}/repo_check/backlog.cap_0270.ac05_packaged_start_smoke"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/repo_check/drivers/cap0270-packaged-start-smoke.cmake")
set_tests_properties(backlog.cap_0270.ac05_packaged_start_smoke PROPERTIES PASS_REGULAR_EXPRESSION "packaged start smoke: OK"
    TIMEOUT 300)
# MG-3785: a program that Windows can't start or that crashes is reported with its status, and the caller's variables stay.
add_test(NAME build.package_check_loader_status
    COMMAND ${CMAKE_COMMAND}
        "-DMG_ROOT=${PROJECT_SOURCE_DIR}"
        "-DMG_TOOL=$<TARGET_FILE:mg_repo_check>"
        "-DMG_STANDIN=$<TARGET_FILE:mg_package_standin>"
        "-DMG_WORK=${CMAKE_BINARY_DIR}/repo_check/build.package_check_loader_status"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/repo_check/drivers/package-check-loader-status.cmake")
set_tests_properties(build.package_check_loader_status PROPERTIES PASS_REGULAR_EXPRESSION "package check loader status: OK"
    TIMEOUT 300)
