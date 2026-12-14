# Batch R6-279 (MG-855): Round 4 and Round 5 documentation checks; parity record tests/repo_check/parity/r6-279.json.
# MG-605: panel reference generated from the MG-584 IA catalogue; fails on an undocumented, extra or stale entry (was
# scripts/panel_reference.py); the cases of the former tests/scripts/test_panel_reference.py run in the self-test.
mg_add_repo_check(NAME docs.panel_reference CHECK panel-reference
    PASS_REGULAR_EXPRESSION "panel reference: [0-9]+ entries, [0-9]+ groups, 0 defects")
mg_add_repo_check(NAME docs.panel_reference_negative CHECK panel-reference ARGS --self-test
    PASS_REGULAR_EXPRESSION "panel reference selftest: all [0-9]+ defects detected")
# MG-625: the 6-brief plan-quality A/B protocol is defined (not run) before any benefit is claimed (was
# scripts/prompt_kit_ab_check.py); negative self-test with 12 mutations.
mg_add_repo_check(NAME docs.prompt_kit_ab_mg625 CHECK prompt-kit-ab
    PASS_REGULAR_EXPRESSION "prompt kit A/B MG-625: 6 briefs, 2 arms, 2 providers, 3 seeds, [0-9]+ metrics, [0-9]+ pinned prompts, 0 defects")
set_tests_properties(docs.prompt_kit_ab_mg625 PROPERTIES TIMEOUT 120)
mg_add_repo_check(NAME docs.prompt_kit_ab_negative CHECK prompt-kit-ab ARGS --self-test
    PASS_REGULAR_EXPRESSION "self-test: [0-9]+/[0-9]+ mutations detected")
set_tests_properties(docs.prompt_kit_ab_negative PROPERTIES TIMEOUT 120)
# MG-628: the plan-quality A/B (v2 control vs v3 guide) is defined, not run; owner-capped runs listed (was
# scripts/songwriter_guide_ab_check.py); negative self-test with 16 mutations.
mg_add_repo_check(NAME docs.songwriter_guide_ab_mg628 CHECK songwriter-guide-ab
    PASS_REGULAR_EXPRESSION "songwriter guide A/B MG-628: 6 briefs, 2 arms, 2 providers, 3 seeds, [0-9]+ metrics, [0-9]+ pinned prompts, [0-9]+ capped runs, 0 defects")
set_tests_properties(docs.songwriter_guide_ab_mg628 PROPERTIES TIMEOUT 120)
mg_add_repo_check(NAME docs.songwriter_guide_ab_negative CHECK songwriter-guide-ab ARGS --self-test
    PASS_REGULAR_EXPRESSION "self-test: [0-9]+/[0-9]+ mutations detected")
set_tests_properties(docs.songwriter_guide_ab_negative PROPERTIES TIMEOUT 120)
# MG-606: the AI-first plan scripted journeys summary, rendered from the task success record (scripted, not a usability result;
# was scripts/round4_journeys_report.py).
mg_add_repo_check(NAME docs.round4_scripted_journeys CHECK round4-journeys
    PASS_REGULAR_EXPRESSION "round4 scripted journeys: OK journeys=8 runs=3")
mg_add_repo_check(NAME docs.round4_scripted_journeys_negative CHECK round4-journeys ARGS --self-test
    PASS_REGULAR_EXPRESSION "round4 scripted journeys selftest: all 5 defects detected")
# MG-608: the AI-first plan accessibility gate report (surfaces from the gate test, owner rows pending, no unsupported claims;
# was scripts/round4_accessibility_gate_check.py).
mg_add_repo_check(NAME governance.round4_accessibility_gate CHECK round4-accessibility-gate
    PASS_REGULAR_EXPRESSION "round4 accessibility gate: OK surfaces=18")
mg_add_repo_check(NAME governance.round4_accessibility_gate_negative CHECK round4-accessibility-gate ARGS --self-test
    PASS_REGULAR_EXPRESSION "round4 accessibility gate selftest: all 6 defects detected")
