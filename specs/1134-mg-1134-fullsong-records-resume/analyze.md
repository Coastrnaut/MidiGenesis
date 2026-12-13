# Specification Analysis Report: MG-1134 FS-C fullsong records and resume

Run 2026-12-11 (speckit-analyze, autonomous); HIGH findings fixed in the same commit.

| ID | Category | Severity | Location(s) | Summary | Disposition |
|----|----------|----------|-------------|---------|-------------|
| C1 | Inconsistency | HIGH | spec FR-001, data-model, research R6, tasks T004/T010 | The settings line and the kept-song name used a fullsong "seed" option; fullsong has none (`rv` option table). | Fixed: seed dropped from the settings line, kept song named `<unit>_s0.mid`, Assumption updated. |
| C2 | Coverage | HIGH | spec FR-001 | Options on main that change requests or limits (`tool-subset`, `tool-turns`, `request-bytes`, `tool-result-bytes`, `guard-families-sha256`, `mock-fail-window`, `target`) were not in the settings line. | Fixed: FR-001 and data-model list them; the line covers every request- or limit-changing fullsong option. |
| A1 | Ambiguity | MEDIUM | spec FR-004 "aisong types" | Types are pinned only in the fixture. | Accepted: `fx/aisong-fields.json` (T003) is the single source and the test reads it. |
| U1 | Underspecification | MEDIUM | tasks T004 | Comparing a record "before this feature" needs a baseline. | Accepted: T007 compares with the same run's record minus the two new blocks (stated in T007). |
| D1 | Dependency | LOW | tasks | Every implement task waits on MG-1127. | Stated in tasks.md header and Dependencies. |

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 | T004, T005 |
| FR-002 | T004, T005 |
| FR-003 | T004 (uses MG-1127) |
| FR-004 | T003, T007, T008 |
| FR-005 | T007, T008 |
| FR-006 | T009, T010 |
| FR-007 | T009, T010 |
| FR-008 | T011, T012, T015 |
| FR-008a | T004, T006, T011 |
| FR-009 | T002 (temporary-folder helpers), all slots |

Success criteria SC-001..SC-006 map to slots resume (1-3), result_fields (4), kept_song (5), qualify_* (6).

Metrics: 11 requirements, 15 tasks, 100% coverage, 0 critical, 2 high (fixed), 2 medium (accepted), 1 low.
Constitution: no conflict (plan Constitution Check).

# Re-run after the extension (2026-12-12)

speckit-analyze, autonomous; HIGH findings fixed in the same commit.

| ID | Category | Severity | Location(s) | Summary | Disposition |
|----|----------|----------|-------------|---------|-------------|
| I1 | Inconsistency | HIGH | spec FR-001 before the extension, MG-1127 slot `resumeIdentity` | The settings line held the mock script, but MG-1127's test resumes one checkpoint with another script, so the new refusal would break it. | Fixed: the script is left out, with the reason in FR-001. |
| I2 | Inconsistency | HIGH | spec FR-004 before the extension, aisong writer | FR-004 named usage fields (`input`, `cache_write`) that aisong does not use while requiring aisong's names. | Fixed: aisong's `input_tokens`, `output_tokens`, `reported`, plus the wire log's names for the rest. |
| U1 | Underspecification | MEDIUM | spec US8-2, task T027 | A pause file that appears while a window is being answered needs a fixed moment in a test. | Accepted: T027 uses a test-only callback of the mock adapter; no product option. |
| U2 | Underspecification | MEDIUM | spec SC-009 | "Requests sent" could include refusals before the send. | Accepted: a request counts as sent when the wire log has its `dispatch` line; refusals have none. |
| P1 | Constitution (privacy) | MEDIUM | spec Edge Cases, FR-011 | `records/` stores answer text. | Accepted: the checkpoint beside it already does; the folder is gitignored, requests and prompts are not stored, and only hashes are committed. |

| Requirement | Tasks |
|---|---|
| FR-010 | T016, T018, T019, T020 |
| FR-011 | T017, T021, T023 |
| FR-012 | T018, T021, T022 |
| FR-013 | T021, T022, T023, T030 |
| FR-014 | T018, T024, T025, T026 |
| FR-015 | T027, T028 |
| FR-016 | T017, T018, T023 |
| FR-017 | T018, T029, T030 |
| FR-018 | T029 |

SC-007..SC-011 map to slots tool_log, lineage (with `core.fullsong_records`), usage_rows, pause and summary.
Metrics: 20 requirements, 32 tasks, 100% coverage, 0 critical, 2 high (fixed), 3 medium (accepted). Unmapped tasks: T031
and T032 (polish). Constitution: no conflict.
