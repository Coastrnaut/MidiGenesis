# MG-727: mg_repo_check mgl-grammar-diff classifies MGL grammar changes (additive, breaking, editorial) and
# fails when docs/mgl/grammar/mgl-1.grammar.json changes structurally without a grammar revision bump; frozen copies and
# revision records in tests/r6/mgl/versions/manifest.json; contract docs/mgl/grammar/versioning.md. A new check (replaces
# no file; parity record tests/repo_check/parity/mg-727.json). Its planted cases also run in governance.r6_repo_check_helpers.
mg_add_repo_check(NAME governance.r6_mgl_grammar_diff CHECK mgl-grammar-diff PASS_REGULAR_EXPRESSION "mgl grammar diff: OK")
# The planted cases alone, for the gate: a check that misses a breaking change would let the grammar revision stand still.
mg_add_repo_check(NAME governance.r6_mgl_grammar_diff_planted CHECK mgl-grammar-diff ARGS --self-test
    PASS_REGULAR_EXPRESSION "self-test: OK")
