# Converge (first look by the building agent): MG-3446

- date 2026-12-24, branch feat/group-9-build-tests-docs; outcome: part, not done (known condition)

Entry point: `mg_repo_check research-records --part registers` (research_records.cpp:141, the part in research_registers.cpp).
Gate test: `backlog.cap_0517.ac01_add_checker_research_ledger` (mg-2149.cmake:4) runs the planted cases of both parts,
passed on 2026-12-24. By hand on this tree the live run stops: "research registers: cannot read claim-evidence-matrix.csv",
rc 2 (C:/GIT/MidiGenesis-tmp/group-logs/g9/live-research-registers.log); the registers live on research/paper, not here.

| Item | (a) path | (b) gate test | Gap |
|---|---|---|---|
| FR-002..FR-010, FR-013, FR-014 rules | research_registers.cpp | cap_0517.ac01 (planted rows per rule, SC-002, SC-004) | no |
| FR-011, FR-012 known-breaks file | research_registers.cpp | cap_0517.ac01 (SC-003) | no |
| FR-001, SC-001 the registers on main pass | live run | none | yes: the inputs are not in this tree (rc 2); owner/research item |

```
PATH      command: mg_repo_check research-records --part registers
INPUT     the claim records, screening files and claim-evidence matrix (research's files)
SEES      on research/paper: "research registers: OK ..."; here: "cannot read claim-evidence-matrix.csv", exit 2
STORED    nothing
KILL      n/a
NOT       a planted unknown review_status fails with rule `review-status` and the row
TEST      backlog.cap_0517.ac01_add_checker_research_ledger (gate tier, planted)
```

Plant: spec-handover/planted-MG-3446-review-status-not-checked.patch; red log in spec-handover/MG-3446-plants-run-2026-12-24/.
T006 stays open (it names quickstart steps on the real registers and a `^(governance|docs)\.` run).
