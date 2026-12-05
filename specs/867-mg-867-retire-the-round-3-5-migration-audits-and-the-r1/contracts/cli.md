# CLI contract: MG-867 (R6-291)

## mg_repo_check round6-migration

```text
mg_repo_check round6-migration --root DIR [--work DIR --round N] [--git EXE]
    [--ledger P] [--manifest P] [--amend-manifest P ...] [--id-map P] [--proposal P] [--experiments P]
    [--plans R1 R2 R3 R4 R5 ACTIVE] [--round6-plan P] [--round5-source P | --round5-source-rev REV]
    [--baseline-ledger P] [--no-validators] [--no-paths] [--self-test] [--parity DIR]
```

Exit 0 OK, 1 problems (or a failed self-test case), 2 unreadable input or unavailable git revision, 3 jobs pending (job
driver only). Output lines as in data-model.md. CTest: governance.round6_migration (job driver, `--self-test`).

## mg_repo_check retired-checks

```text
mg_repo_check retired-checks --root DIR [--files LIST] [--record P] [--self-test]
```

Defects `DEFECT <file>:<line> <text>`; summary `retired checks: <n> records, <m> scripts, <d> defects`; exit 0/1/2.
CTest: governance.r6_retired_checks_recorded.
