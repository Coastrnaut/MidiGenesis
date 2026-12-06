# US3-1 (test_ledger_lint.py test_repository_ledger_lint_with_frozen_part): the real ledger against a git base, with the
# frozen part. The base is the pinned commit (-DLEDGER_REV, the commit the input ledger comes from), not HEAD: with
# --base HEAD every later pass record on main (e.g. MG-675) became a pass -> pending transition of the pinned copy.
# Without LEDGER_REV the default --base HEAD runs (the working tree's ledger against HEAD).
if(DEFINED LEDGER_REV AND NOT LEDGER_REV STREQUAL "")
    set(CASE_ARGS lint --base "${LEDGER_REV}")
else()
    set(CASE_ARGS lint)
endif()
set(EXPECT "ledger lint: OK (0 finding(s))")
set(EXPECT_EXIT 0)
