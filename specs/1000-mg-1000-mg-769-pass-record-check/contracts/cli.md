# Contract: mg_repo_check freeze-pass and authority-matrix

## freeze-pass
`mg_repo_check freeze-pass [--root DIR] [--files LIST] [--matrix REL]` (default matrix tests/governance/r8/authority.json)
- stdout per defect: `FAIL: MG-769: <reason>` or `FAIL: successor: <reason>`.
- pass accepted: `freeze pass: OK (MG-769 pass, 9/9 tasks ticked, 2/2 committed records, successor <id|none>)`, exit 0.
- pending/blocked: `freeze pass: OK (MG-769 <state>, eligible|not eligible: <items>)`, exit 0.
- defects: `freeze pass: FAILED (N problems)`, exit 1. Unreadable ledger, MG-769 absent: `error: ...`, exit 2.
- `--self-test`: `freeze-pass self-test: OK (N cases)` (from the shared self-test driver).

## authority-matrix
`mg_repo_check authority-matrix [--root DIR] [--matrix REL] [--phase before-x06|after-x06]`
- per rule and phase: `<phase> <id> <applies|not yet|closed|not mapped>`.
- `PM sign-off: pending` when `pm_signoff` is empty.
- defects: `FAIL: <rule id|matrix>: <field>: <reason>`, then `authority matrix: FAILED (N problems)`, exit 1.
- ok: `authority matrix: OK (R rules, M not mapped, phases <list>)`, exit 0.

## CTest
- governance.r8_freeze_pass (PASS `freeze pass: OK`), governance.r8_freeze_pass_selftest,
  governance.r8_authority_matrix (PASS `authority matrix: OK`), governance.r8_authority_matrix_selftest.
