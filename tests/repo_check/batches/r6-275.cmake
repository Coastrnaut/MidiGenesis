# Batch R6-275 (MG-851): the handoff check (the evaluation protocol check is run by hand); parity record tests/repo_check/parity/r6-275.json.
# MG-581/MG-610/MG-612: Studio 2.0 and the AI-first plan handoffs against the live ledger (open work and owner actions complete,
# limitations cite evidence, checkpoint current; was scripts/handoff_check.py); the self-test runs its planted cases.
mg_add_repo_check(NAME governance.handoff CHECK handoff PASS_REGULAR_EXPRESSION "handoff: OK")
mg_add_repo_check(NAME governance.handoff_negative CHECK handoff ARGS --self-test
    PASS_REGULAR_EXPRESSION "handoff selftest: all [0-9]+ defects detected")
set_tests_properties(governance.handoff_negative PROPERTIES TIMEOUT 300)
