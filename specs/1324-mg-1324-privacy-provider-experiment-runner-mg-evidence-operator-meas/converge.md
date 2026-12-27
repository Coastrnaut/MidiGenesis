# Converge: MG-1324 (outside reader)

Date: 2026-12-24. Commit: 8d6b3e0d23. Batch: groups-1378-g8. Outcome: **gaps** (5; privacy, the fault cases that once gave a false "0 hits" are outside the gate).

Entry point: `mg_evidence record-scan` (record file or run folder, `--json`): tools/evidence/cli.cpp:117 -> tools/evidence/commands.cpp:72
`recordScanCommand()` -> tools/evidence/record_scan.cpp:843 (S); key rule tools/evidence/secret.cpp, zip tools/evidence/zipstore.cpp;
names :456-477 (`nameState`); UTF-8 arguments manifest tools/evidence/CMakeLists.txt:247.
Tests: in the gate only `backlog.cap_0038.ac01_scan_record_before_leaving_private_r` (evidence;tier_gate; **Passed**;
tests/evidence/record_scan/record_scan.cmake: one leak per kind, nested leak, stored zip, deflated zip refused, refusals).
The 11 fault modes of tests/evidence/record_scan/not_clean.cmake (tests/evidence/CMakeLists.txt:839-845: unreadable,
personal_list, utf16, compressed, paths, secrets, names, links, colours, length_bytes, accented) are all labelled
**evidence;full;tier_gate** and did not run in the gate.

| Item | Caller | Registered gate test | Gap |
|------|--------|----------------------|-----|
| FR-001 | S:843 | cap_0038.ac01 (Passed) | none |
| FR-002 (key rule, escaped/quoted values) | secret.cpp | basic: ac01; escaped forms: record_scan_secrets (`full`) | **partial: variants not in the gate** |
| FR-003 (request ids) | S | ac01 (stored.zip!cells/c1.json:2); variants in _secrets (`full`) | (FR-002 gap) |
| FR-004 (paths: file:///, after colon/option, UNC) | S | ac01 basic; record_scan_paths (`full`) | **partial: the forms that were missed before are not in the gate** |
| FR-005 (account, computer, personal list BOM/UTF-16) | S:456-477 | record_scan_personal_list, _utf16, _accented (`full`) | **gap: not in the gate** |
| FR-006 (no matched string printed; names in file names) | S | ac01; record_scan_names (`full`) | (FR-005 gap) |
| FR-007 (no "0 hits" when a folder is unreadable) | S | record_scan_unreadable (`full`, and may SKIP) | **gap (high): a false-clean case is not in the gate** |
| FR-008 (read only) | S | ac01 | none |
| FR-009 (--json schema) | S | ac01 (record_scan.cmake:105) | none |
| FR-010 (zip entries; compressed and UTF-16 not passed as clean) | zipstore.cpp | ac01 (stored zip, deflated refused :131-134); other compressions in _compressed (`full`) | **partial (high): other compressed forms not in the gate** |
| SC-001, SC-003, SC-004 | | ac01 (Passed) | none |
| SC-002 (planted "API-key only" fault caught) | | ac01 by design | none |
| SC-005 (1,000 files < 10 s) | | not measured in a test | low |
| SC-006 (unreadable parts named) | | _unreadable, _compressed, _links (`full`) | (FR-007 gap) |

T029-T032 (UTF-8 arguments, unreadable names): code present (manifest at tools/evidence/CMakeLists.txt:247, `nameState`), boxes
open, proof test evidence.record_scan_accented is `full`. Money: none. Privacy: this is the scan that runs before a record
leaves the private repository; the in-gate test does not cover the false-clean cases.
