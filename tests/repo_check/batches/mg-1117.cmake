# MG-1117 (F43-D3): the style-band source check reads the C13, C15 and C16 literature records only from the pinned copies
# in tests/fixtures/style-bands/literature/ (sha256 and source commit in pins.json). Registered again for the pending
# feature after Phase 2 D3 (cf1b87619f) retired both names from mg-866-claims.cmake; the check code stayed.
mg_add_repo_check(NAME governance.r6_style_band_sources CHECK style-band-sources
    PASS_REGULAR_EXPRESSION "style band sources: OK")
set_tests_properties(governance.r6_style_band_sources PROPERTIES LABELS governance TIMEOUT 120)
# The output equals the base output on the repository and on a copy root without docs/lab/paper; a changed copy exits 2.
add_test(NAME governance.r8_style_band_pinned
    COMMAND ${CMAKE_COMMAND} "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>" "-DROOT=${PROJECT_SOURCE_DIR}"
            "-DWORK=${CMAKE_BINARY_DIR}/r8_style_band_pinned"
            -P "${PROJECT_SOURCE_DIR}/tests/repo_check/style_band_pinned.cmake")
set_tests_properties(governance.r8_style_band_pinned PROPERTIES LABELS governance TIMEOUT 300
    PASS_REGULAR_EXPRESSION "style_band_pinned: OK")
