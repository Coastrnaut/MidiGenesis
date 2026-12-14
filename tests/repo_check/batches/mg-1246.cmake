# the refactor plan MG-1246: generator and specialist code calls mg::pmath, never the platform sin, cos, tan, log, log2, log10
# or sqrt (bit-reproducible generator math). One batch file per feature, globbed by tests/repo_check/CMakeLists.txt,
# so no shared registration list is edited.
mg_add_repo_check(NAME governance.portable_math_calls CHECK portable-math-calls
    PASS_REGULAR_EXPRESSION "portable math calls: OK")
mg_add_repo_check(NAME governance.portable_math_calls_selftest CHECK portable-math-calls ARGS --self-test
    PASS_REGULAR_EXPRESSION "portable-math-calls self-test: OK")
