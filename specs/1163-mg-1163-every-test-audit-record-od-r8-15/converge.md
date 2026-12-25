# Converge (first look by the building agent): MG-1163

- date 2026-12-24, branch feat/group-9-build-tests-docs; outcome: part (planted cases in the gate; T013 and the live check wait for the gate's core build)

Entry point: `mg_repo_check test-audit` (tools/repo_check/checks/test_audit.cpp:480; id order at :284-289, amendment 001).
Gate tests: `governance.test_audit_selftest` (tests/repo_check/batches/mg-1163.cmake:10, labels `tier_fast,tier_gate`; 3
helper cases, passed on 2026-12-24, C:/GIT/MidiGenesis-tmp/group-logs/g9/test-2.log) and `governance.test_audit_planted`
(mg-1163.cmake:12, label `governance`; the 16 planted cases of tests/governance/repo_structure/test_audit/ through
test_audit.cmake without a build listing). The second was added on 2026-12-24 after the planted duplicate id passed the
3-case self-test (spec-handover/MG-1163-plants-run-2026-12-24/). `governance.test_audit_complete`
(the live table check) stays retired since cf1b87619f.

| Item | (a) path | (b) gate test | Gap |
|---|---|---|---|
| FR-001, FR-002, FR-009, FR-011, FR-012 generation and ids | test_audit.cpp | test_audit_planted (SC-001, SC-002) | no |
| FR-003, FR-005, FR-007, FR-010 check defects | test_audit.cpp | test_audit_selftest (SC-003) | the self-test has 3 cases; not every planted kind of SC-003 is a separate case (reading) |
| FR-004, FR-013 live registration | retired | none | yes: owner item (live run retired by Phase 2 D3) |
| SC-004 rows for every real pair | tests/test-audit.tsv | none | yes: T013 at the recording gate (core Release rows) |

```
PATH      command: cmake -DREPO_CHECK=<mg_repo_check> -DSOURCE=<checkout> -DWORK=<dir> -P tests/governance/repo_structure/test_audit.cmake
INPUT     16 planted censuses and tables (tests/governance/repo_structure/test_audit/)
SEES      "ok   <case>" per case and "test_audit.cmake: all cases ok (16 planted)"
STORED    nothing outside the temp folder
KILL      n/a
NOT       a duplicate id: refused; the planted copy that accepts it is red
TEST      governance.test_audit_planted, governance.test_audit_selftest (gate tier)
```

Plant: spec-handover/planted-MG-1163-duplicate-id-accepted.patch; red log in spec-handover/MG-1163-plants-run-2026-12-24/.
