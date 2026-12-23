# Analysis: MG-4207 (spec.md, plan.md, tasks.md; read 2026-12-22 at 9379d96bec)

No extension hooks (.specify/extensions.yml is absent). Read only; fixes are listed under "Remediation" and applied in a
separate commit.

## Findings

| ID | Category | Severity | Location | Summary | Recommendation |
|---|---|---|---|---|---|
| A1 | Inconsistency | HIGH | tasks.md T001, Paths (CS) | The core check path is given as tests/workspace/core_standalone/; core standalone checks live in tests/core_standalone/ (tests/workspace/CMakeLists.txt:6 registers `core_standalone/...` relative to tests/), and registration also needs `target_link_libraries(... PRIVATE mg_core)` and `mg_apply_flags(...)` | Fix the path and name the two lines in T001 |
| A2 | Constitution (II Qt-free core) | HIGH | tasks.md T002 | "defaultPrivacyPolicy-like policy" in the core check: `defaultPrivacyPolicy()` is in mg::qt and the core check links mg_core only; the account-name term comes from that Qt function | T002 builds a `mg::ai::PrivacyPolicy` naming the planted account name as a personal term; the studio test T010 uses the real default policy |
| A3 | Inconsistency | MEDIUM | spec.md Assumptions ("same behaviour as MG-4173") | MG-4173 now asks before deleting files kept under an unconfirmed setting. Song transcripts are new (nothing wrote them before) and each gets its expiry from the person's own setting when kept (MG-491), so no question applies here | Say that only removal at opening and hourly, with the person told, is meant; no question, because each expiry was fixed under the person's own setting |
| A4 | Underspecification | MEDIUM | plan.md Design 5 | The read-only status line message of FR-001 (as fixed in the checklist re-read) is not in the plan | Add it to Design 5 (T019 already has it) |
| A5 | Coverage | LOW | FR-012 | No-network is by construction (no network type in the touched code); no task asserts it | State it in the converge table as "by construction"; no test |
| A6 | Terminology | LOW | ledger AC-4 "deleting a record" vs spec US4 "deleting a kept transcript" | The recorded exchange itself is never deleted by the person; AC-4 is read as deleting kept transcripts | Keep; the reader judges the reading (Assumption already covers the record) |
| A7 | Coverage | LOW | Edge Case "song store cannot be opened for writing" | T019 names the failure; no test plants it | Add to T009's sibling: a store whose file is locked for writing during the exchange, the answer shown, the status names the miss (T026) |

## Coverage table

| Item | Tasks (code) | Tests | Gap |
|---|---|---|---|
| FR-001 record every exchange, read-only records nothing | T016, T018, T019 | T003, T007, T009 | - |
| FR-002 keep redacted, encrypted, expiry; nothing unencrypted | T015, T017, T019 | T002, T004, T010 | - |
| FR-003 off keeps no text | T017 | T004, T008 | - |
| FR-004 no new MG-180 writer | (none: no task touches .mgaudit) | - | by construction; converge checks the diff |
| FR-005 Tools > Transcripts opens for any song, read-only says why | T017, T020 | T006, T007, T009 | - |
| FR-006 empty list says why | T021 | T008, T007 (other platforms) | - |
| FR-007 expiry at open and hourly, told | T022 | T011 | - |
| FR-008 archive leaves transcripts out | (unchanged MG-491) | T012 | - |
| FR-009 deleting changes no music | (unchanged MG-492) | T013 | - |
| FR-010 accepted score on the newest unlinked exchange | T016, T023 | T005, T014 | - |
| FR-011 failures named, not retried | T016, T019, T023 | T003 (no hook on failure) | A7: store-unavailable not planted |
| FR-012 no network | - | - | A5: by construction |
| SC-001 | T019 | T007 | - |
| SC-002 | T019, T021 | T008 | - |
| SC-003 | T015, T019 | T002, T010 | - |
| SC-004 | T022 | T011 | - |
| SC-005 | - | T013 | - |
| SC-006 | T023 | T014 | - |
| AC-1 planted fault (no layer) | T018, T019 | T007 | - |
| AC-2 off: nothing, list says why | T021 | T008 | - |
| AC-3 redacted, encrypted, expires, out of archive | T015, T017, T022 | T002, T004, T010, T011, T012 | - |
| AC-4 deleting changes no music | - | T013 | A6 reading |
| AC-5 accepted score stored with its session | T016, T023 | T005, T014 | - |

## Metrics

Requirements 12 FR + 6 SC + 5 AC = 23; tasks 25; coverage 23/23 have a task or a test (FR-004 and FR-012 by
construction); ambiguity 0; duplication 0; critical 0; high 2 (A1, A2).

## Remediation (applied in the next commit)

A1, A2 in tasks.md; A3 in spec.md Assumptions (wording only, no FR or SC changed); A4 in plan.md; A7 adds T026.
