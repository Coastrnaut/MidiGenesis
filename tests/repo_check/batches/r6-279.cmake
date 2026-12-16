# Batch R6-279 (MG-855): Round 4 and Round 5 documentation checks; parity record tests/repo_check/parity/r6-279.json.
# MG-605: panel reference generated from the MG-584 IA catalogue; fails on an undocumented, extra or stale entry (was
# scripts/panel_reference.py); the cases of the former tests/scripts/test_panel_reference.py run in the self-test.
mg_add_repo_check(NAME docs.panel_reference CHECK panel-reference
    PASS_REGULAR_EXPRESSION "panel reference: [0-9]+ entries, [0-9]+ groups, 0 defects")
mg_add_repo_check(NAME docs.panel_reference_negative CHECK panel-reference ARGS --self-test
    PASS_REGULAR_EXPRESSION "panel reference selftest: all [0-9]+ defects detected")
