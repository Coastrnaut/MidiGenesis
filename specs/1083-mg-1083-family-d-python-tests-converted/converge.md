# Converge (first look by the building agent): MG-1083

- date 2026-12-24, branch feat/group-9-build-tests-docs; outcome: part (the planted cases are in the gate; the live census is an owner item)

Entry point: `mg_repo_check python-census` (tools/repo_check/checks/python_census.cpp:634; the family D map and audit
files under tests/governance/repo_structure/, python_census.cpp:40, amendment 001). Gate test: `governance.r8_python_census_selftest`
(tests/repo_check/batches/mg-1083.cmake:5, labels `tier_fast,tier_gate`), passed on 2026-12-24, 30 cases
(C:/GIT/MidiGenesis-tmp/group-logs/g9/test-2.log, selftest-python-census.log). The live run `governance.r8_python_census`
stays retired since cf1b87619f; by hand on 2026-12-24 it gives FAIL (69 defects: 62 unknown, 6 reconciliation-drift,
1 retention-untagged; live-python-census.log), because scripts/experiments/review/*.py and others have no census row.

| Item | (a) path | (b) gate test | Gap |
|---|---|---|---|
| FR-001 map rows, FR-002 map defects, FR-007 audit defects | python_census.cpp | r8_python_census_selftest (SC-002: 7 map + 5 audit kinds planted) | no |
| FR-005 starting-test column, FR-006 offline | python_census.cpp | r8_python_census_selftest | no |
| FR-003 slice plan, FR-004 no file change | specs/1083 plan; this group changes no family D file | none (reading) | no |
| SC-001, SC-005 on the real tree | live census | none (retired) | yes: 69 live defects; owner item (restore the live run or retire SC-001/SC-005) |

```
PATH      command: mg_repo_check python-census --self-test
INPUT     planted census, map and audit trees built by the self-test
SEES      "python-census self-test: OK (30 cases)"
STORED    nothing outside the temp folder
KILL      n/a
NOT       a family D file without a row: "map-unknown"; planted run with that check off is red
TEST      governance.r8_python_census_selftest (gate tier)
```

Plant: spec-handover/planted-MG-1083-audit-row-not-required.patch; red log in spec-handover/MG-1083-plants-run-2026-12-24/.
T012 stays open: it names a `^(governance|docs)\.` run, which agents no longer run (cycle-time rule 2).
