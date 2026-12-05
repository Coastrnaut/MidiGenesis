# Batch R6-269 (MG-845): UX baseline, wireframes and design tokens; parity record tests/repo_check/parity/r6-269.json.
# The tool-driven tests of this batch (ux.usability_baseline in tests/qt/CMakeLists.txt, core.pianoroll_palette_oracle
# in tests/pianoroll.cmake) use mg_add_repo_tool_check from cmake/MidiGenesisRepoToolCheck.cmake.
# MG-311: conceptual wireframes (was scripts/ux_wireframes.py); negatives folded into the self-test.
mg_add_repo_check(NAME ux.wireframes CHECK ux-wireframes ARGS check
    PASS_REGULAR_EXPRESSION "wireframes: 14 SVGs, [0-9]+ annotations, 0 defects")
mg_add_repo_check(NAME ux.wireframes_negative CHECK ux-wireframes ARGS --self-test check)
# MG-312: design tokens (was scripts/design_tokens.py); negatives folded into the self-test.
mg_add_repo_check(NAME design.tokens CHECK design-tokens ARGS check
    PASS_REGULAR_EXPRESSION "design tokens: 3 themes, [0-9]+ pairs checked, .*, 0 defects")
mg_add_repo_check(NAME design.tokens_negative CHECK design-tokens ARGS --self-test check)
# MG-314: usability baseline checker on synthetic baselines (was tests/scripts/test_ux_baseline.py).
mg_add_repo_check(NAME ux.usability_baseline_negative CHECK ux-baseline ARGS --self-test verify)
