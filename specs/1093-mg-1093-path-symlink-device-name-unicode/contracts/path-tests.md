# Contract: path tests (MG-1093)

| CTest | Covers |
|---|---|
| core.r8_reliability_paths_contain | FR-001, SC-001, R8F40-AC04 traversal |
| core.r8_reliability_paths_links | FR-002, FR-003, SC-002 |
| core.r8_reliability_paths_root | FR-004, SC-003, R8F40-AC04 allowed root, no parent scan |
| core.r8_reliability_paths_device_names | FR-005, SC-004 |
| core.r8_reliability_paths_unicode | FR-006, SC-005 |
| core.r8_reliability_paths_unicode_cut | FR-007, SC-005 |

Exit codes: 0 pass (prints `reliability_check <case>: OK`), 1 failure, 3 skipped (registered `SKIP_RETURN_CODE 3`).
Map: row F40-17 names these six tests, status covered; R8F40-AC04 required; row F40-18 (junctions) gap.
