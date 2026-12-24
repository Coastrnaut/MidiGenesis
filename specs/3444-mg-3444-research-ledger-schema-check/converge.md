# Converge (first look by the building agent): MG-3444

- date 2026-12-24, branch feat/group-9-build-tests-docs; outcome: part (FR-011 holds for the planted part only, amendment 001 addendum)

Entry point: `mg_repo_check research-records --part ledger` (tools/repo_check/checks/research_records.cpp:141, the part in
research_ledger.cpp). Gate test: `backlog.cap_0517.ac01_add_checker_research_ledger` (tests/repo_check/batches/mg-2149.cmake:4,
label `tier_gate`), passed on 2026-12-24 in 6.3 s (C:/GIT/MidiGenesis-tmp/group-logs/g9/test-2.log). By hand: the
current ledger passes, 771 items, in 0.21 s (live-research-ledger.log; SC-001, SC-003 under 10 s).

| Item | (a) path | (b) gate test | Gap |
|---|---|---|---|
| FR-001..FR-010 | research_ledger.cpp | cap_0517.ac01 (`--self-test`, 143 cases with the registers part) | no |
| FR-011 a governance test on the real ledger | none registered | none | yes: owner item (live run; amendment 001) |
| SC-001, SC-003 | live run by hand | none | yes, as FR-011 |
| SC-002 planted mistakes | self-test | cap_0517.ac01 | no |

```
PATH      command: mg_repo_check research-records --part ledger [--ledger FILE]
INPUT     docs/lab/paper/ledger.json (read only)
SEES      "research ledger: OK, <n> items (pending ..., done ...)"
STORED    nothing (FR-001)
KILL      n/a
NOT       a planted unknown status fails with the item id and reason
TEST      backlog.cap_0517.ac01_add_checker_research_ledger (gate tier, planted)
```

Plant: spec-handover/planted-MG-3444-unknown-status-accepted.patch; red log in spec-handover/MG-3444-plants-run-2026-12-24/.
T005 and A004 stay open: they name a `^(governance|docs)\.` run and two retired test names.
