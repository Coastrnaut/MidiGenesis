# MG-866 part "claims": the MG-650 claims-code alignment checks (former tests/r6/claims_docs/check_claims_docs.py and
# claims_docs.cmake) and the MG-661 style-band source check (former tests/r6/style_bands/check_style_band_sources.py)
# ported to mg_repo_check under their unchanged CTest names, pass patterns and timeouts. Each claims-docs mode runs the
# real check, then its planted negative cases in-process (no child process); the planted cases of both checks also run
# in governance.r6_repo_check_helpers. Parity record tests/repo_check/parity/mg-866-claims.json.
# The claims pass patterns contain ';', which would split a function argument, so they are set after registration.
mg_add_repo_check(NAME governance.r6_readme_status CHECK claims-docs ARGS readme-status)
set_tests_properties(governance.r6_readme_status PROPERTIES TIMEOUT 60
    PASS_REGULAR_EXPRESSION "r6_readme_status: OK round [0-9]+ records [0-9]+; self-test ([0-9]+)/[0-9]+ planted rejected")
mg_add_repo_check(NAME docs.r6_readme_loopback_wording CHECK claims-docs ARGS loopback)
set_tests_properties(docs.r6_readme_loopback_wording PROPERTIES TIMEOUT 60
    PASS_REGULAR_EXPRESSION "r6_readme_loopback_wording: OK [0-9]+ triggers; self-test [0-9]+/[0-9]+ planted rejected")
mg_add_repo_check(NAME docs.r6_engines_determinism_scope CHECK claims-docs ARGS engines)
set_tests_properties(docs.r6_engines_determinism_scope PROPERTIES TIMEOUT 60
    PASS_REGULAR_EXPRESSION "r6_engines_determinism_scope: OK [0-9]+ libm files; self-test [0-9]+/[0-9]+ planted rejected")
mg_add_repo_check(NAME docs.r6_spec215_soft_tempo CHECK claims-docs ARGS spec215)
set_tests_properties(docs.r6_spec215_soft_tempo PROPERTIES TIMEOUT 60
    PASS_REGULAR_EXPRESSION "r6_spec215_soft_tempo: OK commit a7b6f391 full [0-9.]+ warn [0-9.]+; self-test [0-9]+/[0-9]+ planted rejected")

mg_add_repo_check(NAME governance.r6_style_band_sources CHECK style-band-sources
    PASS_REGULAR_EXPRESSION "style band sources: OK")
set_tests_properties(governance.r6_style_band_sources PROPERTIES LABELS governance TIMEOUT 120)
# MG-1117 (F43-D3): the literature records come from pinned copies (tests/fixtures/style-bands/literature/); the output
# equals the base output on the repository and on a copy root without docs/lab/paper; a changed copy exits 2.
add_test(NAME governance.r8_style_band_pinned
    COMMAND ${CMAKE_COMMAND} "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>" "-DROOT=${PROJECT_SOURCE_DIR}"
            "-DWORK=${CMAKE_BINARY_DIR}/r8_style_band_pinned"
            -P "${PROJECT_SOURCE_DIR}/tests/repo_check/r8/style_band_pinned.cmake")
set_tests_properties(governance.r8_style_band_pinned PROPERTIES LABELS governance TIMEOUT 300
    PASS_REGULAR_EXPRESSION "style_band_pinned: OK")
