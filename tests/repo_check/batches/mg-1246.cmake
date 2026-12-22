# the refactor plan MG-1246, extended by MG-3786: code that makes or writes notes calls mg::pmath, never a platform function whose
# last digit may differ (sin, exp, pow, ...; bit-reproducible generator math). One batch file per feature, globbed by tests/repo_check/CMakeLists.txt,
# so no shared registration list is edited.
mg_add_repo_check(NAME governance.portable_math_calls CHECK portable-math-calls
    PASS_REGULAR_EXPRESSION "portable math calls: OK")
mg_add_repo_check(NAME governance.portable_math_calls_selftest CHECK portable-math-calls ARGS --self-test
    PASS_REGULAR_EXPRESSION "portable-math-calls self-test: OK")
