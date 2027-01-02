# Batch plan item 271 (MG-847): accessibility review, owner walkthrough and screenshot inventory checks; parity record
# tests/repo_check/parity/r6-271.json.
# MG-540: owner Narrator and high-contrast walkthrough (scripts, records, limitations; results only when recorded)
# (was scripts/accessibility_review_check.py).
mg_add_repo_check(NAME governance.accessibility_review CHECK accessibility-review
    PASS_REGULAR_EXPRESSION "accessibility review: OK")
# MG-2560 (R8-287 AC-2): every page, dock, panel and dialog of the catalogue has its scripts or a reason.
mg_add_repo_check(NAME backlog.r8_287.ac02 CHECK accessibility-review
    PASS_REGULAR_EXPRESSION "accessibility review: OK")
mg_add_repo_check(NAME governance.accessibility_review_negative CHECK accessibility-review ARGS --self-test
    PASS_REGULAR_EXPRESSION "accessibility review selftest: all [0-9]+ defects detected")
# MG-569: owner walkthrough checklist (items pending, references exist, feedback dated and sourced, wording)
# (was scripts/owner_walkthrough_check.py).
mg_add_repo_check(NAME governance.owner_walkthrough CHECK owner-walkthrough
    PASS_REGULAR_EXPRESSION "owner_walkthrough_check: OK")
mg_add_repo_check(NAME governance.owner_walkthrough_negative CHECK owner-walkthrough ARGS --self-test
    PASS_REGULAR_EXPRESSION "self-test: OK")
# MG-302/MG-431/MG-609: native on-screen screenshot inventory (was scripts/screenshot_inventory.py). Registered only in
# builds with the Qt studio tests, as before (the tool target mg_studio_tests is created later in tests/qt).
# governance.screenshot_inventory checks the committed MG-302 and MG-609 manifests (completeness against
# inventory.json and the IA catalogue, hashes of the committed PNGs) without a display; the self-test builds synthetic
# MG-609 manifests and requires every injected defect to fail. ux.screenshot_inventory_plan runs the tool's dry run
# offscreen through r6-271/screenshot_driver.cmake (no window, no image) and then plan-check. The native capture is the
# same driver with -DMODE=capture, run by a person on purpose and never a CTest.
if(MIDIGENESIS_BUILD_QT)
    mg_add_repo_check(NAME governance.screenshot_inventory CHECK screenshot-inventory ARGS check
        PASS_REGULAR_EXPRESSION "screenshot_inventory: OK")
    set_tests_properties(governance.screenshot_inventory PROPERTIES TIMEOUT 60)
    mg_add_repo_check(NAME governance.screenshot_inventory_selftest CHECK screenshot-inventory ARGS self-test
        PASS_REGULAR_EXPRESSION "screenshot_inventory selftest: all [0-9]+ defects detected")
    set_tests_properties(governance.screenshot_inventory_selftest PROPERTIES TIMEOUT 120)
    # MG-3443: the studio's own theme list and the observed contrast theme of Windows are kept apart. The self-test must name
    # all three planted mix-ups as detected ('.' also matches a line end in a CMake pattern).
    mg_add_repo_check(NAME backlog.mg_3443.ac01 CHECK screenshot-inventory ARGS self-test
        PASS_REGULAR_EXPRESSION "defect os contrast in the studio theme list: detected.*defect os contrast malformed: detected.*defect os contrast without studio themes: detected")
    set_tests_properties(backlog.mg_3443.ac01 PROPERTIES TIMEOUT 120 FAIL_REGULAR_EXPRESSION "MISSED|selftest: FAIL")
    add_test(NAME ux.screenshot_inventory_plan
        COMMAND ${CMAKE_COMMAND}
            -DMODE=plan-run
            "-DTOOL=$<TARGET_FILE:mg_studio_tests>"
            -DPROGRAM=screenshot_inventory
            "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>"
            "-DROOT=${PROJECT_SOURCE_DIR}"
            "-DOUT=${CMAKE_CURRENT_BINARY_DIR}/screenshot-plan"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/repo_check/r6-271/screenshot_driver.cmake")
    set_tests_properties(ux.screenshot_inventory_plan PROPERTIES TIMEOUT 600
        PASS_REGULAR_EXPRESSION "screenshot plan: OK"
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    set_property(GLOBAL APPEND PROPERTY MG_REPO_CHECK_REGISTRATIONS "ux.screenshot_inventory_plan\tscreenshot-inventory")
endif()
