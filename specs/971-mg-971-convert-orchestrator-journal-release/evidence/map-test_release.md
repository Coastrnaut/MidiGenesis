old: tests/r6/release/test_release.py assertions: 44 new: tests/r6/release/release.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) and if(TARGET mg_evidence) (recorded guard change; the old form fell back to evidence.py without the target)

Counting rule (MG-970 research R6): one site per `ck.expect` call in the old file, a loop body counted once (recount
2026-12-08: 44; the spec's 54 also counted the imported test_reproduce helpers, whose two committed_root sites are
asserted here as the setup ids RLC-000/RLV-000/RLU-000). Subject: `mg_evidence release assemble|check` run as a
subprocess on a planted root built by tests/r6/hb (the old side ran each case once per tool, evidence.py and
`mg_evidence release`).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 96 | assemble exits 0, outcome assembled or assembled_with_findings | complete | RLC-001 | exact |
| 101 | SC-001 every registered entry once, registry order | complete | RLC-002 | exact |
| 103 | FR-002 every row has exactly the nine fields | complete | RLC-003 | exact |
| 105 | E81 row: a run outcome, result re-run | complete | RLC-004 | exact |
| 107 | E86 row: not_run, reason names paid, outcome null | complete | RLC-005 | exact |
| 115 | FR-003/D5 family and round-level adjusted p copied (evidence.release_rows in process) | complete | RLC-006 | equivalent |
| 118 | census-only root: no family, round level m 0 | complete | RLC-007 | exact |
| 121 | FR-002 manifest fields evidence, run, bundle, selfcheck, reproduce, e26, drift, citations, outputs | complete | RLC-008 | exact |
| 122 | bundle content and environment roots set, verify verified | complete | RLC-009 | exact |
| 124 | FR-011 an assembly from --run is not of record | complete | RLC-010 | exact |
| 125 | reproduce and E26 recorded as not_run | complete | RLC-011 | exact |
| 127 | drift clean on the planted manuscript | complete | RLC-012 | exact |
| 128 | citations without inputs recorded as not_run | complete | RLC-013 | exact |
| 130 | FR-001 step order | complete | RLC-014 | exact |
| 133 | FR-006 README links and names | complete | RLC-015 | exact |
| 135 | outputs hashed: lineage/ and claim-table.md | complete | RLC-016 | exact |
| 137 | SC-004 docs/lab/paper/ unchanged | complete | RLC-017 | exact |
| 139 | intact release verifies | complete | RLC-018 | exact |
| 143 | US1/AC3 a missing entry is named (incomplete, E81) | complete | RLC-019 | exact |
| 147 | missing run folder: exit 3 | complete | RLC-020 | exact |
| 152 | run without a bundle: outcome run_failed, no manifest | complete | RLC-021 | exact |
| 155 | two run sources: exit 2 | complete | RLC-022 | exact |
| 156 | check with no manifest: exit 3 | complete | RLC-023 | exact |
| 163 | FR-010 no network module imported by evidence.py | complete | RLC-024 | equivalent |
| 170 | assemble exits 0 | verify | RLV-001 | exact |
| 180 | US2/AC1 intact release verifies | verify | RLV-002 | exact |
| 183 | US2/AC2 changed bundle byte: hash_mismatch | verify | RLV-003 | exact |
| 187 | manifest content root differs: hash_mismatch naming content_root | verify | RLV-004 | exact |
| 192 | failed self-check: selfcheck_failed | verify | RLV-005 | exact |
| 197 | US2/AC3 a reason newly backed outside the rules: claim_status_mismatch naming C01-R1 | verify | RLV-006 | exact |
| 205 | a stale adjusted p: holm_mismatch | verify | RLV-007 | exact |
| 209 | US2/AC4 drift is a finding, never a defect | verify | RLV-008 | exact |
| 213 | reproduce differs: reproduce_differs | verify | RLV-009 | exact |
| 217 | a changed output is named: hash_mismatch naming results-summary.md | verify | RLV-010 | exact |
| 238 | assemble on the bin root exits 0 (per changed key field) | reuse | RLU-001 | exact |
| 241 | SC-003 binary sha256 alone never forces a re-run (E81 reused) | reuse | RLU-002 | exact |
| 242 | US3/AC2 E82 re-run naming the changed key field | reuse | RLU-003 | exact |
| 244 | FR-011 an assembly on the recorded evidence build is of record | reuse | RLU-004 | exact |
| 246 | D1 the re-run result replaces the committed one | reuse | RLU-005 | exact |
| 249 | FR-008 no machine path in the manifest | reuse | RLU-006 | exact |
| 258 | US3/AC3 a binary match without a source-commit match is re-run | reuse | RLU-007 | exact |
| 274 | the slot binaries are required | guard | RLX-001 | exact |
| 280 | the planted root is never the repository checkout | guard | RLX-002 | exact |
| 287 | a crash is a failure, never an OK | guard | RLX-003 | exact |

Equivalent rows: RLC-006: `release assemble` recomputes family-table.json in its `claims holm` step and never reads a
planted table (drift note 2026-12-08), so the copy is asserted on the assembled output: each manifest row's adjusted_p
and round_adjusted_p equal the assembled family table's members (null where the entry is in no family); the old file
called evidence.release_rows in process with hand-written 0.02/0.04/1.0 inputs. RLC-024: the old file walked
evidence.py's imports for socket, urllib, http, requests, asyncio and ssl; the migrated release command is C++, so its
sources (the mg_evidence tool folder's .cpp and .h files) are scanned for network APIs (winsock, ws2tcpip,
sys/socket.h, netdb.h, arpa/inet.h, winhttp, wininet, curl/, qnetwork, openssl/). The setup steps `claims holm|table`
and `tables` run as `mg_evidence claims holm|table` and `mg_evidence tables render` (old: evidence.py). The single-tool
run replaces the per-tool loop (MG-955), as in the journal maps.
