# Batch K (lead request after the batch J Mac fix of ra_coupled_cells): a generator takes at most one random draw per
# function-call argument list, since C++ leaves the order of argument evaluation open (MSVC and Clang differ). One batch
# file per check, globbed by tests/repo_check/CMakeLists.txt, so no shared registration list is edited.
mg_add_repo_check(NAME governance.rng_draw_order CHECK rng-draw-order
    PASS_REGULAR_EXPRESSION "rng draw order: OK")
mg_add_repo_check(NAME governance.rng_draw_order_selftest CHECK rng-draw-order ARGS --self-test
    PASS_REGULAR_EXPRESSION "rng-draw-order self-test: OK")
