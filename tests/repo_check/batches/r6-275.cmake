# Batch R6-275 (MG-851): handoffs and the evaluation protocol; parity record tests/repo_check/parity/r6-275.json.
# MG-581/MG-610/MG-612: Studio 2.0 and the AI-first plan handoffs against the live ledger (open work and owner actions complete,
# limitations cite evidence, checkpoint current; was scripts/handoff_check.py); the self-test runs its planted cases.
mg_add_repo_check(NAME governance.handoff CHECK handoff PASS_REGULAR_EXPRESSION "handoff: OK")
mg_add_repo_check(NAME governance.handoff_negative CHECK handoff ARGS --self-test
    PASS_REGULAR_EXPRESSION "handoff selftest: all [0-9]+ defects detected")
set_tests_properties(governance.handoff_negative PROPERTIES TIMEOUT 300)
# MG-643: Round 5 handoff (docs/lab/engineering/rounds/round5/handoff.md) against the live ledger: every Round 5 ID
# once with an allowed status, "pass" only when the ledger records pass, owner holds, resume and prompt blocks, cited
# paths, privacy (was scripts/round5_handoff_check.py); negative self-test with one injected defect per rule.
mg_add_repo_check(NAME docs.round5_handoff CHECK round5-handoff PASS_REGULAR_EXPRESSION "round5 handoff: OK")
set_tests_properties(docs.round5_handoff PROPERTIES TIMEOUT 120)
mg_add_repo_check(NAME docs.round5_handoff_negative CHECK round5-handoff ARGS --self-test
    PASS_REGULAR_EXPRESSION "round5 handoff selftest: all [0-9]+ defects detected")
set_tests_properties(docs.round5_handoff_negative PROPERTIES TIMEOUT 120)
# MG-315: Studio 2.0 evaluation protocol (owner walkthroughs, optional consenting sessions, accessibility, local
# instrumentation); rejects automation or owner walkthroughs presented as participant research (was
# scripts/evaluation_protocol_check.py); the cases of the former tests/scripts/test_evaluation_protocol_check.py run
# in the self-test.
mg_add_repo_check(NAME governance.evaluation_protocol CHECK evaluation-protocol
    PASS_REGULAR_EXPRESSION "evaluation protocol: OK")
mg_add_repo_check(NAME governance.evaluation_protocol_negative CHECK evaluation-protocol ARGS --self-test
    PASS_REGULAR_EXPRESSION "evaluation protocol selftest: all [0-9]+ defects detected")
