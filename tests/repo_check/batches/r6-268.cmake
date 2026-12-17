# Batch R6-268 (MG-844): UX inventory and capability checks; parity record tests/repo_check/parity/r6-268.json.
# MG-309: capability map (no orphaned studio feature) and the information-architecture guide sections
# (was scripts/ux_capability_check.py with its library scripts/ux_gui_inventory.py).
mg_add_repo_check(NAME ux.capability_map CHECK ux-capability
    PASS_REGULAR_EXPRESSION "capability map: [0-9]+ mapped, [0-9]+ extracted, 0 orphans, 0 stale, 0 defects")
mg_add_repo_check(NAME ux.capability_map_negative CHECK ux-capability ARGS --self-test)
# MG-584: the AI-first plan information-architecture catalogue covers every inventory menu, action, dock, dialog and Studio 2.0
# dock tab; no primary item homed only in the View menu, Panels tab or palette (was scripts/ia_catalogue_check.py).
mg_add_repo_check(NAME governance.ia_catalogue CHECK ia-catalogue
    PASS_REGULAR_EXPRESSION "ia catalogue: [0-9]+ items, [0-9]+ inventory ids covered, 0 orphans, 0 defects")
mg_add_repo_check(NAME governance.ia_catalogue_negative CHECK ia-catalogue ARGS --self-test
    PASS_REGULAR_EXPRESSION "ia catalogue selftest: all [0-9]+ defects detected")
# MG-1021 (refactor group F03-AC02): the two critical tests above read typed data only (catalogue, inventory JSON, GUI/source
# scan, ledger's AI-first plan ids); the docs view of the catalogue is checked here, in the docs-view class.
mg_add_repo_check(NAME docs.ia_catalogue_view CHECK ia-catalogue ARGS --docs-view
    PASS_REGULAR_EXPRESSION "ia catalogue: [0-9]+ items, [0-9]+ inventory ids covered, 0 orphans, 0 defects")
# MG-302: baseline UX inventory (was scripts/ux_inventory.py). Needs the studio enumeration tool, so it exists only in
# builds with the Qt studio tests, as before. ux.inventory_drift runs the tool offscreen three times through
# r6-268/ux_inventory_driver.cmake (never shown, no network, temporary settings) and fails on any drift of
# tools/repo_check/data/ux/inventory.*; regenerate with the same driver and -DMODE=generate.
if(MIDIGENESIS_BUILD_QT)  # same guard as the Qt studio tests (tests/qt); the runner target is created later
    mg_add_repo_check(NAME ux.inventory_negative CHECK ux-inventory ARGS --self-test)
    add_test(NAME ux.inventory_drift
        COMMAND ${CMAKE_COMMAND}
            -DMODE=check
            "-DTOOL=$<TARGET_FILE:mg_studio_tests>"
            "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>"
            "-DROOT=${PROJECT_SOURCE_DIR}"
            "-DWORK=${CMAKE_BINARY_DIR}/repo_check/ux_inventory_drift"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/repo_check/r6-268/ux_inventory_driver.cmake")
    # TIMEOUT 300: three runs (usually 2-8 s each), plus room for one hung run that the driver stops at 90 s and repeats
    # (a single 120 s CTest timeout on a loaded windows-ci shard, 2026-12-17). It writes only its own WORK folder.
    set_tests_properties(ux.inventory_drift PROPERTIES RESOURCE_LOCK qt-offscreen TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    set_property(GLOBAL APPEND PROPERTY MG_REPO_CHECK_REGISTRATIONS "ux.inventory_drift\tux-inventory")
endif()
