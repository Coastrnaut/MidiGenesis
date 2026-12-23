# Specification Analysis Report: MG-4113

Read-only analysis of spec.md, plan.md and tasks.md (2026-12-22, slot 7).

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | MEDIUM | tasks T002 | `studio edit apply` builds on a named base; the helper must pass the head it read | Pass `--base-revision <head id>` read through a read-only store before each command |
| U2 | Underspecification | MEDIUM | tasks T005; contract | The studio command line's exit code for `ws.health.*` refusals is the studio table's, not necessarily 5 | Assert a non-zero exit and the error code `ws.health.corrupt`; report the exit code seen |
| C1 | Coverage | LOW | spec FR-004 | Backup and the studio opening are not exercised by this feature's tests | Accept: backup's whole-history check is unchanged (backup.cpp:143, test_ws_cli_backup); the opening is MG-4049's ac01 |
| I1 | Inconsistency | LOW | spec US2 vs tasks T004 | "older version" vs "the oldest edited version" | Accept: the oldest edited version is one older version |
| A1 | Assumption | LOW | spec Assumptions | `midigenesis_ws command/branch/...` keep the whole-history check | Accept and name it in the report as a follow-up candidate, not in this fault |

**Coverage table (FR/SC/AC → where met):**

| Key | Has task? | Task IDs | Met by (file or test) |
|-----|-----------|----------|------------------------|
| FR-001 current versions checked, damage refuses | yes | T007-T009 | health.h/health.cpp `checkWriteScope`; studio_host.cpp write path; ac03 |
| FR-002 count independent of history (<= 1.2x) | yes | T003, T008 | ac01 |
| FR-003 what the write uses is verified | yes | T001 | sqlite_store.cpp:187 (`put` re-hash), :211 (`get` re-hash); service.cpp:72 `loadEnvelope` |
| FR-004 whole history at opening, health, backup | yes | T004, T011 | ws_cli.cpp:921, backup.cpp:143, MG-4049 `checkSongFile`; ac02 |
| FR-005 refused write: bytes unchanged, object named | yes | T005, T010 | ac03 |
| FR-006 one rule with MG-4049 | yes | T009, T011 | research R5 |
| FR-007 person's way + planted fault | yes | T002-T006, T012 | tests/workspace_qt/test_mg4113_save_check.cpp; T012 |
| SC-001 | yes | T003 | ac01 |
| SC-002 | yes | T004 | ac02 |
| SC-003 | yes | T005 | ac03 |
| AC-1 (lead) | yes | T003, T007-T009 | as FR-001/FR-002 |
| AC-2 (lead) [planted: damaged older version] | yes | T004, T011 | ac02 |
| AC-3 (lead) [planted: damaged object the write uses] | yes | T005, T010 | ac03 |
| AC-4 (lead) | yes | T009, T011 | research R5; MG-4049 |

**Constitution alignment**: no issue (the check is Qt-free in mg_core; reads only; no network).

**Unmapped tasks**: none.

**Metrics**: requirements 7 FR + 3 SC + 4 AC; tasks 13; coverage 100%; ambiguity 0; duplication 0; critical 0; medium 2
(U1, U2: met inside T002 and T005).

**Next actions**: no critical issue; proceed to /speckit-implement with U1 and U2 met in the test.
