# Converge: MG-1326 (outside reader)

Date: 2026-12-24. Commit: 8d6b3e0d23. Batch: groups-1378-g8. Outcome: **converged** (one scope note).

Entry points: `mg_evidence job-timing record | check | show`: tools/evidence/cli.cpp:117 -> tools/evidence/commands.cpp:78
`jobTimingCommands()` -> tools/evidence/job_timing_commands.cpp:96 (record), :150 (check), :189 (show); unit
tools/evidence/job_timing.{h,cpp} (JobTimer with injected clock, checkTiming).
Tests (all in the gate, Passed): backlog.cap_0040.ac01_job_interval_contains_provider and
backlog.cap_0040.ac02_provider_source_distinct_when_unavailable (mg_evidence_job_timing_test, tests/evidence/CMakeLists.txt:876-880),
backlog.cap_0040.ac03_refuse_wall_time_copied_into_provider (tests/evidence/job_timing/check.cmake, C; labels evidence;tier_gate).

| Item | Caller | Registered gate test | Promise text checked | Gap |
|------|--------|----------------------|----------------------|-----|
| FR-001, FR-002, FR-010 | job_timing.cpp JobTimer; `job-timing record` | cap_0040.ac01 (injected delays) | - | none |
| FR-003, FR-005 | checkTiming | cap_0040.ac02, ac03 (C:63-79) | - | none |
| FR-004 | checkTiming span inside job | cap_0040.ac01, ac03 ("a call outside the job") | - | none |
| FR-006 | `job-timing check` :150 | cap_0040.ac03 (one reason per planted line, C:79) | - | none |
| FR-007 | fixed record fields (marks, counts, sources only) | by construction; ac03 lines | - | none |
| FR-008 | `job-timing show` | cap_0040.ac03 ("timing: not_recorded", C:132) | yes | none |
| FR-009 | injected clock, planted records | all three | - | none |
| FR-011 | `job-timing show` :189 | cap_0040.ac03 ("refused: malformed" row, C:128) | yes | none |
| SC-001..SC-005 | | as above | - | none |

Scope note (spec.md:188-189, plan.md:88-89): no driver writes marks yet; the paid-run client adopting `job-timing record` is
a separate id. Until then no real run gets a timing record. The 14 task boxes are unticked although the code is on main.
Money/privacy/lost work: none.
