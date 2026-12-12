```text
# MG-1201 targeted tests (agent-ninja-release, test token, -j 8), branch feat/mg-1201-core-step-narrow after merging origin/main
## run 1: ^governance\. (before fixes) and ^docs\.
tests_governance.log:97% tests passed, 11 tests failed out of 415
tests_governance.log:	921 - governance.r6_corpus_census (Skipped)
tests_governance.log:	924 - governance.r6_critique_stored_corpus (Skipped)
tests_governance.log:	1060 - governance.r6_evidence_build_record (Failed)      governance tier_fast tier_gate
tests_governance.log:	1142 - governance.r7_cmake_scripts_portable (Failed)     governance tier_fast tier_gate
tests_governance.log:	1160 - governance.temp_leak (Failed)                     governance tier_fast tier_gate
tests_governance.log:	1163 - governance.r8_dispositions (Failed)               governance tier_fast tier_gate
tests_governance.log:	1176 - governance.r6_repo_check_helpers (Failed)         tier_fast tier_gate
tests_governance.log:	1185 - governance.r6_readme_status (Failed)              tier_fast tier_gate
tests_governance.log:	1663 - governance.r6_test_honesty (Failed)               governance tier_fast tier_gate
tests_governance.log:	1706 - governance.r8_ledger_stale (Failed)               governance ledger_cpp tier_fast tier_gate
tests_governance.log:	1707 - governance.r8_status_accounting (Failed)          governance ledger_cpp tier_fast tier_gate
tests_governance.log:	1708 - governance.r8_later_id_ordering (Failed)          governance ledger_cpp tier_fast tier_gate
tests_governance.log:	1709 - governance.r8_ledger_backlog (Failed)             governance ledger_cpp tier_fast tier_gate
tests_docs.log:100% tests passed out of 49
## fixes after run 1: r7_cmake_scripts_portable expected commands, r8_dispositions rows, r6_test_honesty (exit code decides)
## run 2: feature tests + gate/evidence/audit/portability/dispositions/honesty tests
 1/15 Test    #1: governance.r8_test_temp_reset .....................   Passed    1.20 sec
 2/15 Test #1174: governance.gate_core_step_dropped_list ............   Passed   16.84 sec
 3/15 Test #1334: governance.gate_evidence ..........................   Passed   17.46 sec
 4/15 Test #1335: governance.gate_evidence_negative .................   Passed   23.02 sec
 5/15 Test #1134: governance.r6_gate_redact_home ....................   Passed    3.62 sec
 6/15 Test #1177: governance.r6_repo_check_batch_parity .............   Passed   10.49 sec
 7/15 Test #1142: governance.r7_cmake_scripts_portable ..............   Passed   29.34 sec
 8/15 Test #1175: governance.gate_core_step_dropped_list_selftest ...   Passed   15.01 sec
 9/15 Test #1135: governance.r6_gate_known_flaky ....................   Passed   37.40 sec
10/15 Test #1163: governance.r8_dispositions ........................   Passed   10.51 sec
11/15 Test #1420: governance.test_audit_complete ....................   Passed   41.82 sec
12/15 Test #1663: governance.r6_test_honesty ........................   Passed   12.61 sec
13/15 Test #1130: governance.r6_gate_workflow_manifest_equal ........   Passed   59.07 sec
14/15 Test #1131: governance.r6_gate_workflow_resume ................   Passed  240.30 sec
15/15 Test #1176: governance.r6_repo_check_helpers ..................***Failed  Required regular expression not found. Regex=[repo_check self-test: OK
93% tests passed, 1 tests failed out of 15
	1176 - governance.r6_repo_check_helpers (Failed)         tier_fast tier_gate
## remaining failures, not from this branch (base 3176487dc records branch state, ledger unchanged here):
governance.r6_repo_check_helpers / r6_readme_status: README states 1194 records, ledger 1218 (allocations MG-1201..1224 of the base)
governance.r8_ledger_stale, r8_status_accounting, r8_later_id_ordering, r8_ledger_backlog: ledger_cpp cases on the base ledger
governance.r6_evidence_build_record: EBR-007, waived (docs/lab/engineering/gates/ebr-007-waiver.json)
governance.temp_leak: cannot judge because r6_repo_check_helpers failed
## run 3 (amendment 001): same targeted set
 1/15 Test #1335: governance.gate_evidence_negative .................   Passed    0.89 sec
 2/15 Test #1142: governance.r7_cmake_scripts_portable ..............   Passed    1.08 sec
 3/15 Test #1135: governance.r6_gate_known_flaky ....................   Passed    1.24 sec
 4/15 Test #1163: governance.r8_dispositions ........................   Passed    1.36 sec
 5/15 Test #1334: governance.gate_evidence ..........................   Passed    0.75 sec
 6/15 Test #1134: governance.r6_gate_redact_home ....................   Passed    0.13 sec
 7/15 Test    #1: governance.r8_test_temp_reset .....................   Passed    0.09 sec
 8/15 Test #1175: governance.gate_core_step_dropped_list_selftest ...   Passed    0.67 sec
 9/15 Test #1663: governance.r6_test_honesty ........................   Passed    1.97 sec
10/15 Test #1130: governance.r6_gate_workflow_manifest_equal ........   Passed    2.34 sec
11/15 Test #1174: governance.gate_core_step_dropped_list ............   Passed    1.27 sec
12/15 Test #1420: governance.test_audit_complete ....................   Passed    2.50 sec
13/15 Test #1177: governance.r6_repo_check_batch_parity .............   Passed    1.26 sec
14/15 Test #1131: governance.r6_gate_workflow_resume ................   Passed   21.50 sec
15/15 Test #1176: governance.r6_repo_check_helpers ..................***Failed  Required regular expression not found. Regex=[repo_check self-test: OK
93% tests passed, 1 tests failed out of 15
	1176 - governance.r6_repo_check_helpers (Failed)         tier_fast tier_gate
remaining failure: governance.r6_repo_check_helpers README record count of the base (as before)
```
