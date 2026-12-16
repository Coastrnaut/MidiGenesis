mg_add_repo_check(NAME docs.r6_readme_loopback_wording CHECK claims-docs ARGS loopback)
set_tests_properties(docs.r6_readme_loopback_wording PROPERTIES TIMEOUT 60
    PASS_REGULAR_EXPRESSION "r6_readme_loopback_wording: OK [0-9]+ triggers; self-test [0-9]+/[0-9]+ planted rejected")
mg_add_repo_check(NAME docs.r6_engines_determinism_scope CHECK claims-docs ARGS engines)
set_tests_properties(docs.r6_engines_determinism_scope PROPERTIES TIMEOUT 60
    PASS_REGULAR_EXPRESSION "r6_engines_determinism_scope: OK [0-9]+ libm files; self-test [0-9]+/[0-9]+ planted rejected")
mg_add_repo_check(NAME docs.r6_spec215_soft_tempo CHECK claims-docs ARGS spec215)
set_tests_properties(docs.r6_spec215_soft_tempo PROPERTIES TIMEOUT 60
    PASS_REGULAR_EXPRESSION "r6_spec215_soft_tempo: OK commit a7b6f391 full [0-9.]+ warn [0-9.]+; self-test [0-9]+/[0-9]+ planted rejected")
