# Specification Analysis Report: MG-1379

Run of `/speckit-analyze` on spec.md, plan.md, tasks.md (with research.md, data-model.md, the contract) and the
constitution 3.1.0. Each finding was fixed in the same commit; the "Fix" column says where.

| ID | Category | Severity | Location(s) | Summary | Fix |
|----|----------|----------|-------------|---------|-----|
| C1 | Coverage | MEDIUM | spec FR-008, tasks T006 | The privacy rule (no prompt, key, credential or path in a code) had no check | T006 now also asserts every `reason_code` is a dotted identifier of lower-case letters, digits, `_` and `.` (no spaces, no `/` or `\`) |
| C2 | Coverage | MEDIUM | spec FR-004, tasks T006 | "Prose unchanged" had no assertion | T006 now compares each item's `detail` and `fallback.reason` with the MG-2870 text of the same run shape (the strings in src/cli/studio/studio_song_launch.cpp) |
| U1 | Underspecification | LOW | spec Edge Cases bullet 2, tasks | Late budget refusals (reserve, dispatch mark) happen only without `--dry-run` and are not planted | spec Edge Cases bullet 2 now says they follow the same rule by construction (the one `failure.code` path) and are not separately planted; no task added |
| I1 | Inconsistency | LOW | tasks T006 vs quickstart | quickstart says "no reservation" while T006 names `studio budget show`; the field read was not named | T006 now names `usage.requests == 0` of the `studio` session in `studio budget show --json` |

## Coverage summary

| Requirement | Has task? | Task IDs |
|---|---|---|
| FR-001 code on the refused item, from the dispatch | yes | T002, T003, T004, T006 |
| FR-002 no code on ok / not_checked | yes | T003, T006 |
| FR-003 fallback.reason_code in the refusal error result only | yes | T004, T006 |
| FR-004 prose unchanged | yes | T003, T006 |
| FR-005 dry and non-dry parity | yes | T006 (e) |
| FR-006 no change to refusal, send, reserve, resend, switch | yes | T004, T006 (calls 0, no branch, no request) |
| FR-007 schema description | yes | T005, T008 |
| FR-008 no sensitive text in codes | yes | T006 |
| FR-009 mock only | yes | T006 |
| SC-001..SC-004 | yes | T006 (SC-001..003), T009 (SC-004) |

**Constitution alignment**: no conflict (CLI layer only; consent before the first call and budget admission unchanged;
no send, reservation, resend or silent switch on a refusal; mock provider only).

**Unmapped tasks**: none (T001, T008, T009 are process tasks).

**Metrics**: 9 functional requirements, 4 success criteria, 9 tasks, coverage 100%, ambiguities 0, duplications 0,
critical issues 0. After the fixes: 0 open findings.
