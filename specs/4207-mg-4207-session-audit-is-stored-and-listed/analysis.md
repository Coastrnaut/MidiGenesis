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

## Converge table (2026-12-22, redone after the lead's FR-010 correction; written only, nothing compiled: T024 owed)

Paths: MW src/gui/mainwindow.cpp, CSV src/gui/composer_session.cpp, TC src/gui/transcript_controls.cpp, A
src/ai/consent/audit.cpp, P include/midigenesis/ai/provider.h, PA src/workspace/provider_audit.cpp, TV
src/workspace/transcripts.cpp, PF src/qt/provider_factory.cpp, D src/gui/document.cpp, R src/orchestration/roles/role.cpp,
C src/orchestration/coordinator.cpp; CS tests/core_standalone/mg4207_session_record_check.cpp, ST
tests/gui/test_mg4207_session_record.cpp.

| Item | Met by (code) | Met by (test) | Gap |
|---|---|---|---|
| FR-001 recorded with the song; read-only records nothing, said once | MW:310 (applySessionRecord; read-only note MW:318), PF:431, PA:221, PA:240 | CS:134, ST:366, ST:417, ST:727 | - |
| FR-002 kept text redacted as MG-4171, encrypted, expiry | A:311, A:329, MW:333, TV:232 | CS:110, CS:158, ST:451 | - |
| FR-003 off keeps no text | TV:232 (off returns false before anything) | CS:158, ST:394 | - |
| FR-004 no new MG-180 writer | no change to any .mgaudit writer | - | by construction |
| FR-005 Tools > Transcripts for any song, read-only says why | MW:3034, D:659, TV (withVault) | CS:207, ST:366, ST:417 | - |
| FR-006 empty list says why | TC:78, TC:211, MW:3058 | ST:394, ST:366 (other platforms) | - |
| FR-007 expiry at open and hourly, told | MW:356, MW:836, MW:839 | ST:489 | - |
| FR-008 archive leaves transcripts and records out | see the table of 2026-12-23 | | |
| FR-009 deleting changes no music | unchanged MG-492 dialog | ST:555 | - |
| FR-010 accepted score only on the exchange the change carries | P:184, PA:239, R:99, R:483, R:519, C:337, CSV:560, CSV:598, MW:374, MW:399, MW:831 | CS:134 (the response names its row), CS:188, ST:631 | known limits named in the spec (saved session, replayed turns, no song record) |
| FR-011 failures named, never retried | MW:293 (exchange), MW:333 (transcript), MW:374 (score) | CS:134, ST:694, ST:710 | - |
| FR-012 no network | no network code added | - | by construction |
| Edge: store not writable | MW:293 | ST:694 | - |
| Edge: transcript save fails | MW:333 | ST:710 | - |
| Edge: failed or refused exchange; nothing to keep | PA:240, A:338, MW:335 | CS:110, ST:727 | - |
| Edge: legacy project | MW:3034 (unchanged message) | - | unchanged behaviour, not tested here |
| SC-001 1 row, 1 kept, 1 listed | as FR-001/002 | ST:366 | - |
| SC-002 off: 1 row, 0 kept, reason | as FR-003/006 | ST:394 | - |
| SC-003 0 planted values | A:311 | CS:110, ST:451 (Windows; 0 kept elsewhere, ST:366) | - |
| SC-004 expired gone at reopen, "1 removed" | MW:356 | ST:489 | - |
| SC-005 fingerprint and version count unchanged | - | ST:555 | - |
| SC-006 offline approval links 0, own change links exactly its exchange | as FR-010 | ST:631 | - |
| AC-1 session run keeps its record (planted: no layer) | PF:431, MW:310 | ST:366 | - |
| AC-2 off: no text, list says why, window tells the record | see the table of 2026-12-23 | | |
| AC-3 redacted, encrypted, expires (out of archive: table of 2026-12-23) | A:311, TV:232, MW:356 | CS:110, CS:158, ST:451, ST:489 | - |
| AC-4 deleting changes no music | see the table of 2026-12-23 | | |
| AC-5 accepted score hash stored with its own exchange | as FR-010 | CS:188, ST:631 | - |

Outcome: converged except the owed run T024. The earlier "newest unlinked exchange" rule (linkLatestOpenExchange, T005,
T016, T023) is replaced by T030-T033 (lead decision 2026-12-22); its planted fault is today's rule, caught by ST:631.

## Converge table for the record without text (2026-12-23, after an independent reading; written only, T024 and T034-T039 owed)

An independent reader found that the record without text went into the portable archive (AC-3), could not be deleted (AC-4)
and was not named in the window (AC-2). Further paths: SQ src/workspace_qt/sqlite_store.cpp, ME src/workspace/store.cpp, AR
src/workspace/archive.cpp, BK src/workspace/backup.cpp, OR src/workspace/archive_open_report.cpp, WS src/cli_ws/ws_cli.cpp,
PT tests/workspace_qt/test_workspace_portable_transcripts.cpp, TT tests/gui/test_transcript_controls.cpp. Line numbers of
the commit that adds this table.

| Item | Met by (code) | Met by (test) | Gap |
|---|---|---|---|
| FR-008 default archive holds neither text nor record; protected one keeps both; earlier archives open; it is said | AR:386, BK:388, SQ:2341, OR (exchangeRecordsLeftOut), WS:654, MW exportArchive | PT:189, PT:228, PT:290, ST:523 | - |
| FR-013 the window tells the record, on or off | TC:219 | ST:583 | - |
| FR-014 all records deleted with their transcripts, no music, no number twice | TV:190, ME:847, SQ:1512, SQ:1684, TC:265 | CS:238, PT:252, ST:583, TT (tab order) | after an import the numbers start again; waiting changes are not saved with their exchange, so none can name an old one |
| SC-007 | as FR-008 | PT:189, PT:228, ST:523 | - |
| SC-008 | as FR-014 | CS:238, ST:583 | - |
| AC-2 off: no text; the list says why; the window says a record without text is kept | TV (keepExchangeTranscript), TC:211, TC:219 | ST:394, ST:583 | - |
| AC-3 out of the archive, the record too | as FR-008 | PT:189, ST:523 | - |
| AC-4 deleting, with or without text, changes no music | as FR-014 | ST (deletingAKeptTranscriptChangesNoMusic), CS:238, PT:252, ST:583 | - |
| US4 AS4 a waiting change is not linked to a later exchange | SQ:1684, ME:847 | CS:238 (link refused), PT:252 (number on a file) | not driven through the window |
| US4 AS5 read-only song | TV (withVault), TC updateEnabled | CS:238, ST:417 | - |
