# Tasks: A withdrawn consent never comes back by itself (MG-4365)

**Input**: Design documents from `specs/4365-mg-4365-withdrawn-consent-stays-withdrawn/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/

**Tests**: written first. Two real processes; "sleeping" is a stop at a named step that the test ends, never a wait for time. A consent place of their
own in a temporary folder.

**A box is ticked only from a log; the log's name stands beside it.**

## Phase 1: Setup

- [ ] T001 Reproduce on the version before this change, seen red: the sleeper brings a withdrawn provider consent back; two windows do the same for Claude Code without a sleep; a waking writer removes another's lock, tests/core_standalone/mg4365_withdrawal_check.cpp, tests/qt/test_claude_cli_studio_route.cpp
- [x] T002 Register the named tests `backlog.mg_4365.*`, tests/core/CMakeLists.txt, tests/qt/CMakeLists.txt (met: outside reading converge-4365-g12.md; log 5256-s1green-test.log at ee55d715a2)

## Phase 2: Foundational

- [x] T003 Test `no_withdrawal_is_lost`: two processes store 100 withdrawals together: 100 entries, 100 numbers, none changed afterwards; the same on a disk without the one-step naming (test switch); a store lock held by a third program does not delay them; a withdrawal that can't be kept still removes the consents from the shared file (FR-001, FR-006, SC-004), tests/core_standalone/mg4365_withdrawal_check.cpp (met: outside reading converge-4365-g12.md; log 5256-s1green-test.log at ee55d715a2)
- [x] T004 The record as in contracts/withdrawal-record.md: add, read, "is this consent taken back", withdrawals that could not be stored, closing a gap; safe for several threads, include/midigenesis/workspace/consent_withdrawals.h, src/workspace/consent_withdrawals.cpp (met: converge-4365-g12.md, second reading, D; log mg-4962-g13/key-test.log at 3ecb35dab8)

## Phase 3: User Story 1 - Withdrawn stays withdrawn (P1)

**Goal**: no old state brings a consent back, on any way.

**Independent Test**: withdraw in the first program, let the second write, send on each way.

- [x] T005 [US1] Test `withdrawn_stays_withdrawn`: the sleeper writes after the withdrawal; the command line, the provider in the studio, the AI verbs, Claude Code and a song batch refuse or ask; after a new yes all five send, in both programs; the clock set back changes nothing; a yes that waits for the lock while the person withdraws does not count (FR-002, FR-003, SC-001, SC-002), tests/core_standalone/mg4365_withdrawal_check.cpp, tests/qt/test_consent.cpp (met: outside reading converge-4365-g12.md; log 5256-s1green-test.log at ee55d715a2)
- [x] T006 [US1] Test `open_window_obeys`: a second window with "always", with "this session" and with a Claude Code consent; withdraw in the first; its next send asks, also on a connection that is open (FR-004), tests/qt/test_consent_gate.cpp, tests/qt/test_claude_cli_studio_route.cpp (met: outside reading converge-4365-g12.md; log 5256-s1green-test.log at ee55d715a2)
- [x] T007 [US1] Test `bytes_as_before`: without a withdrawal the four kinds of consent files are the same bytes as before, and no folder is made; entries hold no key, account, song name or path; rights answers and marks of imports stay after a withdrawal (FR-009, FR-010, FR-011, SC-006), tests/core_standalone/mg4365_withdrawal_check.cpp (met: outside reading converge-4365-g12.md; log 5256-s1green-test.log at ee55d715a2)
- [x] T008 [US1] `after` in the grant, written only when above 0; `load` leaves covered grants out; a missing `after` is 0 (FR-007), include/midigenesis/workspace/consent_store.h, src/workspace/consent_store.cpp (met: converge-4365-g12.md, second reading, D; log mg-4962-g13/key-test.log at 3ecb35dab8)
- [x] T009 [US1] The window: withdrawing writes the entry first and then clears; session consents have an `after`; the gate asks before each send, include/midigenesis/qt/consent.h, src/qt/consent.cpp (met: converge-4365-g12.md, second reading, D; log mg-4962-g13/key-test.log at 3ecb35dab8)
- [x] T010 [US1] The undo of a failed connection takes only its own consent away and writes no entry, src/qt/claude_connect_service.cpp (met: converge-4365-g12.md, second reading, D; log mg-4962-g13/key-test.log at 3ecb35dab8)
- [x] T011 [US1] Claude Code: `after` in the entry of the song, the record asked at every check, **Withdraw consent** writes `claude_code`, src/qt/cli_studio_route.cpp (met: outside reading converge-4365-g12.md)
- [x] T012 [US1] AI verbs and song batches: `after`, the record asked before each send; the batch ends with `consent.stale`, reason `withdrawn`, src/ai/api_verb_route.cpp, src/ai/factory/factory_run.cpp (met: outside reading converge-4365-g12.md)

## Phase 4: User Story 2 - In doubt the program asks (P1)

**Goal**: doubt never sends.

**Independent Test**: each row of "Reading" in the contract, then a yes.

- [x] T013 [US2] Test `in_doubt_asks`: an empty entry, a cut-off one, an unknown `covers`, a missing number, fewer entries than a consent notes: no old consent counts, a new yes counts; a folder that can't be listed: nothing is sent, the message says why, the command line ends with 8 and `studio.consent.withdrawals_unreadable` (FR-005, SC-003), tests/core_standalone/mg4365_withdrawal_check.cpp (met: outside reading converge-4365-g12.md; log 5256-s1green-test.log at ee55d715a2)
- [x] T014 [US2] The command line: the code above; `studio consent show` shows a withdrawn consent as not recorded (FR-012), src/cli/studio/studio_provider.cpp, src/cli/studio/studio_critique.cpp, src/cli/studio/studio_critique_s5a.cpp (met: outside reading converge-4365-g12.md)

- [x] T024 [US2] Test `command_line_obeys`: a yes on the command line, a withdrawal by another program: `studio consent show` shows it as not recorded, `studio provider send` with the mock is refused with 8, a new yes works (FR-012), tests/core_standalone/mg4365_withdrawal_check.cpp, tests/cli/studio/consent/consent.cmake (met: outside reading converge-4365-g12.md; log 5256-s1green-test.log at ee55d715a2)

- [x] T025 [US2] Session 2026-12-26: closing a gap doesn't put a consent behind a withdrawal that came after its yes; the last-but-one case of `in_doubt_asks` and the planted fault 4365-closed-gap-outruns-withdrawal (FR-005), src/workspace/consent_withdrawals.cpp, tests/core_standalone/mg4365_withdrawal_check.cpp (met: outside reading converge-4365-g12.md; log 5256-s1green-test.log at ee55d715a2; its planted fault is T019)

- [x] T026 [US1] Session 2026-12-27: the withdrawal comes while a request waits: `withdrawalWhileARequestWaits`, tests/qt/test_consent_gate.cpp; `withdrawalBeforeTheProgramStarts`, tests/qt/test_claude_cli_studio_route.cpp (met: outside reading converge-4365-g12.md; log 5256-s1green-test.log at ee55d715a2)
- [x] T027 [US1] Session 2026-12-27: `withdrawalsStayInTheProfile`, tests/qt/test_studio_profile.cpp (met: outside reading converge-4365-g12.md; log 5256-s1green-test.log at ee55d715a2)

## Phase 5: User Story 3 - No program steps on another's write (P2)

**Goal**: a writer without its lock writes and removes nothing.

**Independent Test**: take the lock over while its owner stands still.

- [x] T015 [US3] Test `lock_has_an_owner`: the first writer stands still, its lock is taken over, the second writes, a third waits; the first wakes: `ws.consent.store_busy`, the file has the second's bytes, the lock of the second is there, the third did not get in beside it; two writers at one dead lock, before and after the second look (MG-4642) (FR-008, SC-005), tests/core_standalone/mg4365_withdrawal_check.cpp (met: outside reading converge-4365-g12.md; log 5256-s1green-test.log at ee55d715a2)
- [x] T016 [US3] The owner's word in the lock, read before the replacement and before the removal; a look and a removal are one step for all programs, src/workspace/consent_store.cpp (met: outside reading converge-4365-g12.md)
- [x] T028 [US3] Session 2026-12-28: a program is killed while it holds the lock, or an older version left its lock: the last part of `lock_has_an_owner`; a withdrawal holds at once, a yes gets in when the lock is older than 60 seconds or its time lies in the future (the clock was set back) (FR-006, FR-008), tests/core_standalone/mg4365_withdrawal_check.cpp, src/workspace/consent_store.cpp (met: outside reading converge-4365-g12.md; log 5256-s1green-test.log at ee55d715a2)

## Phase 5b: User Story 4 - Withdraw on the command line (P2)

**Goal**: one command takes everything back and says what it did.

**Independent Test**: the built command line program, run as a person does.

- [x] T021 [US4] Test `command_withdraws_all`: each kind of consent given; the command runs without input and asks nothing; its answer names each kind with its number; then none of the five ways sends, in an open window neither; without a consent: exit 0 and the words for it; `--dry-run` writes nothing; no key, account, song name or path in the answer (FR-015, FR-016, SC-007), tests/cli/studio/consent/consent.cmake, tests/core_standalone/mg4365_withdrawal_check.cpp (met: converge-4365-g12.md, second reading, D; log mg-4962-g13/key-test.log at 3ecb35dab8; the words still wait for the owner)
- [x] T022 [US4] Test `command_names_what_was_not_stored`: a place that can't be written: exit 8, `studio.consent.withdrawal_not_stored`, the answer names what was removed and what still counts; a write-protected consent file: exit 0, the old entries are named, and nothing sends (FR-016, SC-007), tests/core_standalone/mg4365_withdrawal_check.cpp (met: converge-4365-g12.md, second reading, D; log mg-4962-g13/key-test.log at 3ecb35dab8)
- [x] T029 [US4] Test `given_place_is_never_left`: a place given by `MIDIGENESIS_CONSENT_STORE` whose folder is missing is made there, one that can't be written is refused with 8; a planted user's own place is neither written nor counted (FR-014, FR-015), src/cli/studio/studio_provider.cpp, tests/core_standalone/mg4365_withdrawal_check.cpp; governance.own_consent_store: every test has a place of its own, tools/repo_check/checks/own_consent_store.cpp (met: converge-4365-g12.md, second reading, D; logs mg-4962-g13/key-test.log and key-consent-place.log at 3ecb35dab8)
- [x] T030 [US4] Test `many_old_entries`: 273 old entries, some of which this version can't read, and a damaged file: everything is withdrawn, at once, in one short answer (FR-015, FR-016), tests/core_standalone/mg4365_withdrawal_check.cpp (met: converge-4365-g12.md, second reading, D; log mg-4962-g13/key-test.log at 3ecb35dab8)
- [x] T031 [US1] Session 2026-12-28, after the outside reading (S1): `held_file_delays_nothing`: another program has consent-store.json in use and lets nobody read it: `studio consent withdraw` is in force within 3 seconds, in every program; the old entries go when the file is free in time, else they stay and are named (FR-004, FR-006), src/workspace/consent_store.cpp, src/cli/studio/studio_provider.cpp, src/qt/consent.cpp, tests/core_standalone/mg4365_withdrawal_check.cpp; the window's part is T025 of MG-4353 (seen red at 12d22c06f1 in 5256-s1red-test.log; green in the logs of 2026-12-28 at ee55d715a2: 5256-s1green-test.log and 5256-s1product-test.log)
- [x] T032 [US4] Session 2026-12-28, after the outside reading (S2): every test has a folder of its own for its consent store and its withdrawals; governance.own_consent_store names two tests that share one, tests/CMakeLists.txt, tools/repo_check/checks/own_consent_store.cpp (governance.own_consent_store green in the logs of 2026-12-28 at ee55d715a2: 5256-s1green-test.log and 5256-s1product-test.log)
- [x] T023 (`closeout/box-verdicts-g14.md`, second batch, outside reader at b8af58b861: cmdConsentWithdraw in studio_provider.cpp, its row in the generated command list renewed in e0f9d1cc16; owner decision 472; backlog.mg_4365.command_withdraws_all, .command_line_obeys, .command_names_what_was_not_stored and governance.r6_cli_parity green in gate 14, MG-1807 run 20261228T230637Z) [US4] The command as in contracts/withdraw-command.md, with its row in the list of commands, src/cli/studio/studio_provider.cpp

## Phase 6: Polish

- [x] T017 (`closeout/reading-4365-t017.md`: the docs/cli/README.md row of `studio consent withdraw`, corrected in 4feb6d262d on integ/gate-14, equals A9's command-list sentence of `closeout/wording-gate-12.md` letter for letter, read by the ledger recorder, who built none of it; owner decision 476; the other documents per the outside reader's box verdicts, `closeout/box-verdicts-g14.md`) [P] The documents: the record, what is done in doubt, the limits that stay, the command to withdraw (FR-013), docs/cli/README.md; docs/guides/privacy-security.md with the messages of MG-4353 (its T023), after the owner's yes
- [x] T018 A test names the readers of consents (research.md, section 5) and fails when a new one does not use the rule, tests/core_standalone/mg4365_withdrawal_check.cpp (met: converge-4365-g12.md, second reading, D; `readers_use_the_rule` in the log mg-4962-g13/key-test.log at 3ecb35dab8)
- [ ] T019 The planted faults of quickstart.md (thirteen, the two of the command included): each turns exactly its test red, quickstart.md
- [x] T020 (`closeout/box-verdicts-g14.md`, second batch, outside reader at b8af58b861; all 13 registered backlog.mg_4365.* (the report says 15), test_claude_cli_studio_route and governance.own_consent_store green in gate 14, MG-1807 run 20261228T230637Z, test-product.log sha256 a774eb993d) The tests of the changed areas pass with current programs; no test contacts a provider or starts Claude Code (FR-014), tests/core_standalone/mg4365_withdrawal_check.cpp

## Dependencies & Execution Order

T001 to T004; T005 to T007 before T008 to T012; T013 before T014; T015 before T016; T021 and T022 before T023, after T004 and T008; then T017 to T020.
MG-4353 and MG-4337 build on this.

## Parallel Example

T017 beside T016.

## Implementation Strategy

User story 1 first; it alone closes the privacy fault. Best as one group with MG-4353 and MG-4337 and one gate.

## How to go on (2026-12-27)

MG-4365 and MG-4353 are joined by hand on f161d67781 (check/g11-a with MG-5234). Nothing of the join is built or run.

1. Merge the tip of check/g11-a, then configure and build in the slot.
2. Run `^(backlog\.mg_4365\..*|backlog\.mg_4353\..*|core\.mg4201_.*|test_consent|test_consent_gate|test_studio_profile|test_claude_cli_studio_route|test_api_verb_route|test_provider_studio|test_mg4735_one_count)$`,
   with the list of tests that nobody runs outside the gate. New and never compiled: T026 and T027.
3. Tick from the log, then an outside reading. The generated lists are renewed by the lead.
4. It doesn't join main before the owner's yes to the texts (T017, T021 to T023, and T023 of MG-4353).
