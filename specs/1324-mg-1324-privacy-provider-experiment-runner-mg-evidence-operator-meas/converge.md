# Converge: MG-1324 (feat/r7-g011-privacy at e5534f35f9)

Checked by reading the code and against the runs of 23 December 2026 (plan.md Results). S = tools/evidence/record_scan.cpp,
T = tests/evidence/record_scan/record_scan.cmake (backlog.cap_0038.ac01_scan_record_before_leaving_private_r).

| Item | Where it is met | Proof | Gap |
|------|-----------------|-------|-----|
| FR-001 | S `record-scan` command (usage S:355), registered in tools/evidence/commands.cpp | T passes | none |
| FR-002 | S:237 (the runner's own secret-like rule) | T: key hits 2 | none |
| FR-003 | S:50-79 (`req_` and `msg_` with 16 or more letters or digits, request-id fields and headers) | T: request_id hits 2 | none |
| FR-004 | S:100 | T: absolute_path hits 3 | none |
| FR-005 | S:127-243 (account, computer, e-mail addresses, personal list) | T: personal hits 4 | none |
| FR-006 | S:311 (file, line, kind only) | T: no matched text in the report | none |
| FR-007 | S exit 0 only with 0 hits and every file read | T: clean folder exits 0 | none |
| FR-008 | S reads only; no process or socket code | T: hashes identical before and after | none |
| FR-009 | S `--json`, schema mg.evidence.record_scan/1 | T json case | none |
| FR-010 | S:251-255 (stored zip read; a compressed or zip64 entry refused), S:284 (.git refused) | T: stored.zip hit, deflated zip and repository refused | none |
| SC-001 | | T: 4 of 4 kinds, clean file 0 | none |
| SC-002 | T section 6: a keys-only result fails the same comparison (the planted fault is a test case, plan.md V) | T | none |
| SC-003 | | T: no planted string in the text or JSON report | none |
| SC-004 | | T: file hashes identical | none |
| SC-005 | | 1,000 files in 368 ms (plan.md Results) | none |

Outcome: converged. tasks.md is unchanged.
