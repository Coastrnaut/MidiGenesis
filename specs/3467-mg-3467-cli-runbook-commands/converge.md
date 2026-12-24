# Converge (first look by the building agent): MG-3467

- date 2026-12-24, branch feat/group-9-build-tests-docs; the converge that counts is the outside one on the part's last commit
- outcome converged (code from f77eb68ffd, already in integ/rolling; this group adds the plant and this record)

Entry point: `mg_real_run --help` (tests/tools/real_validation.cpp:9874) read by tests/evidence/cli_backend/runbook.cmake:9-11,
registered in tests/evidence/cli_backend/cli_backend.cmake:29-39. Gate tests (labels `docs,tier_fast,tier_gate`):
`docs.cli_runbook`, `docs.cli_runbook_selftest`; both passed on 2026-12-24 (C:/GIT/MidiGenesis-tmp/group-logs/g9/test-2.log).

| Item | (a) path | (b) gate test | Gap |
|---|---|---|---|
| FR-001 preflight and `--backend cli` lines | docs/lab/engineering/runs/cli-backend-runbook.md (cli_backend.cmake:33), checked by runbook.cmake | docs.cli_runbook | no |
| FR-002 `--help` lists each command and its options, reads and sends nothing | real_validation.cpp:9874 | docs.cli_runbook | no |
| FR-003 unknown command or option fails | runbook.cmake mg_real_run compare | docs.cli_runbook_selftest | no |
| FR-004 planted unknown option, unknown command, good fixture | fixtures beside runbook.cmake | docs.cli_runbook_selftest | no |
| FR-005 other checks unchanged | no edit to mg_evidence or mg_repo_check | docs.cli_runbook | no |
| SC-001, SC-002 | as above | both | no |

```
PATH      command: cmake -DEVIDENCE=<mg_evidence> -DREPO_CHECK=<mg_repo_check> -DREAL_RUN=<mg_real_run> -DRUNBOOK=<page> -P tests/evidence/cli_backend/runbook.cmake
INPUT     the runbook page; the three tools' --help
SEES      "cli-runbook: OK commands=<n> ..."
STORED    nothing
KILL      n/a (only --help runs; nothing is sent or written)
NOT       a planted `mg_real_run` line with an unknown option or command fails, naming the line
TEST      docs.cli_runbook, docs.cli_runbook_selftest (gate tier)
```

Plant: C:/GIT/MidiGenesis-tmp/spec-handover/planted-MG-3467-option-not-compared.patch; red log in spec-handover/MG-3467-plants-run-2026-12-24/.
