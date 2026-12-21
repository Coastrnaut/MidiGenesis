# MG-2005: a forbidden dependency reached through a helper header or target is a violation too; the planted cases run
# first, then the present repository (tools/repo_check/checks/architecture.cpp).
mg_add_repo_check(NAME governance.architecture_indirect CHECK architecture ARGS --indirect
    PASS_REGULAR_EXPRESSION "architecture indirect: OK \\([1-9][0-9]* planted cases\\)")
