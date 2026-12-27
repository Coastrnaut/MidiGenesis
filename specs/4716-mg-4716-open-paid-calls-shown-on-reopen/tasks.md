---

description: "Task list for MG-4716: open paid Claude API calls shown on reopen"
---

# Tasks: Open paid Claude API calls are shown when the studio reopens (MG-4716)

**Input**: Design documents from `specs/4716-mg-4716-open-paid-calls-shown-on-reopen/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/reopen-notice-and-journals.md, quickstart.md

**Tests**: requested (test-first). Scripted mock provider only, no network; GUI tests with `QT_QPA_PLATFORM=offscreen`
(spec FR-010). Builds and tests through the build and test tokens, Release, agent Ninja preset (quickstart.md).

**Organization**: by user story: US1 notice (P1, MVP), US2 pooling (P2), US3 journals (P2).

## Format: `[ID] [P?] [Story] Description`

- **[P]**: can run in parallel (different files, no dependency on an unfinished task)
- **[Story]**: US1, US2, US3 from spec.md

---

## Phase 1: Setup

- [x] T001 Merge current main into the group branch, then check open MG-4666 and MG-4667 branches for edits to src/gui/mainwindow.cpp, src/gui/ai_connection.cpp and src/ai/api_verb_route.cpp and record any divergence in specs/4716-mg-4716-open-paid-calls-shown-on-reopen/research.md R7 (the ledger bind is the lead's step, `mg_ledger bind`, before implement) (evidence: C:/GIT/MidiGenesis-tmp/spec-handover/mg-4716/ research.md R7 divergence note)

---

## Phase 2: Foundational (blocks every story)

- [x] T002 Extend `OpenCall` in include/midigenesis/ai/api_verb_route.h:80-87 with `worstMicros` ("`worst_micros`; -1 when missing, shown as unknown"), `mock` ("`mock`; false when missing") and `journal` ("`journal`; empty = shared"), and fill them in `openCalls` in src/ai/api_verb_route.cpp:117-138 (data-model.md OpenCall) (evidence: C:/GIT/MidiGenesis-tmp/spec-handover/mg-4716/ green-direct.log core:all)
- [x] T003 Add `OpenCallsRead { calls, damagedLines, folderUnreadable }` and `openCallsOf(folder, projectId)` to include/midigenesis/ai/api_verb_route.h and src/ai/api_verb_route.cpp: reads only `folder/projects/<projectKey(projectId)>/calls.jsonl`, pairs open and close by `call`, oldest first (`at`, then `call`), counts unparsable lines (skipped, "never repaired"), never writes or creates, a missing folder or file gives an empty result (contract §openCallsOf) (evidence: C:/GIT/MidiGenesis-tmp/spec-handover/mg-4716/ green-direct.log core:all (open_calls_of)) (Reworded 2026-12-26: the field is `damagedLines` now; for the next reader.)
- [x] T004 Take the claude-api folder rule out of src/gui/ai_connection.cpp:1241-1242 into one function `verbApiFolder()` (declared in src/gui/ai_connection.h) used by the route build and by the notice (evidence: C:/GIT/MidiGenesis-tmp/spec-handover/mg-4716/ green-direct.log gui (verbApiFolder compare))

**Checkpoint**: core reader and folder rule ready; stories can start.

---

## Phase 3: User Story 1 - An unanswered paid request is shown when the song reopens (Priority: P1) MVP

**Goal**: at every song opening, the open API calls of that song's project are shown in one box; nothing is sent, booked or
written.

**Independent Test**: plant an open call for the song's project key, start the studio offscreen with that song, read the
notice text and count 0 scripted provider requests (quickstart scenarios 1-7).

### Tests for User Story 1 (write first, expect them to fail)

- [x] T005 [P] [US1] In tests/ai/budget/api_verb_route_check.cpp add case `open_calls_of`: open lines for two projects, one closed pair, a torn last line, a missing folder (no folder created), 25 open lines; expect only the asked project's calls, oldest first, `damagedLines == 1`, `worstMicros`, `mock` and `journal` read as in data-model.md (evidence: C:/GIT/MidiGenesis-tmp/spec-handover/mg-4716/ red-direct.log case open_calls_of, green-direct.log core:all) (Reworded 2026-12-26: the field is `damagedLines` now; for the next reader.)
- [ ] T006 ~~[P] [US1] In tests/ai/budget/api_verb_route_check.cpp add case `reopen_notice_text`: compare `reopenNoticeText` byte for byte with the contract text for 1 call, a mock call, 25 calls ("and 5 more", 20 lines listed), an unreadable line and an unreadable folder; empty text for no calls (evidence: C:/GIT/MidiGenesis-tmp/spec-handover/mg-4716/ red-direct.log case reopen_notice_text, green-direct.log)~~ Not done as written: replaced by T063 (the text now ends a group with "and N older ones").
- [x] T007 [US1] In tests/gui/test_api_verb_route.cpp add an offscreen case: plant `claude-api/projects/<key>/calls.jsonl` with one open line for the song's project and one for another project; open the song through `MainWindow::openSongWorkspace`; the notice sink records exactly one box naming only the song's call; scripted provider 0 requests; SHA-256 of `calls.jsonl` and of every journal unchanged and no new file; a second opening shows the box again; a read-only opening shows it and writes nothing; a song file without a workspace with an open line under the "studio-song" key shows it (evidence: C:/GIT/MidiGenesis-tmp/spec-handover/mg-4716/ red-direct.log gui FAIL! openCallsShownAtReopen, green-direct.log gui) (revised by Phase 8: T032, J4716 B1)

### Implementation for User Story 1

- [ ] T008 ~~[US1] Add `reopenNoticeText(const OpenCallsRead&)` to include/midigenesis/ai/api_verb_route.h and src/ai/api_verb_route.cpp with the exact contract text (owner wording OD-2): title line, the fixed sentences, at most 20 lines "`<yyyy-MM-dd HH:mm UTC>` - `<model>` (key `<key label>`), reserved `<amount> USD`[, mock]" using the route's `usd()` ("reserved amount unknown" in place of "reserved `<amount> USD`" when `worstMicros` is -1), then "and N more" and the unreadable sentences; empty when nothing is to be shown (evidence: C:/GIT/MidiGenesis-tmp/spec-handover/mg-4716/ green-direct.log core:all)~~ Not done as written: replaced by T063 (the text now ends a group with "and N older ones").
- [x] T009 [US1] Add `MainWindow::showOpenApiCalls(const std::string& projectId)` in src/gui/mainwindow.cpp (declared in src/gui/mainwindow.h): `openCallsOf(verbApiFolder(), projectId)`, then one modal `QMessageBox` with an OK button when the text is not empty, through an injectable notice sink for tests (as `askApiConsentBox`, src/gui/api_verb_transport.cpp:46-49); builds no route, reads no settings or key, writes nothing (evidence: C:/GIT/MidiGenesis-tmp/spec-handover/mg-4716/ green-direct.log gui)
- [x] T010 [US1] Call `showOpenApiCalls` after the song is open in `MainWindow::openSongWorkspace` (src/gui/mainwindow.cpp:1872, after MG-833's recovery in src/gui/document.cpp:1625-1634 and after MG-4667's messages when present) with the workspace song id, and after the song-file open path (src/gui/mainwindow.cpp:2806) with "studio-song" (src/gui/api_verb_transport.cpp:41-44); read-only openings included (evidence: C:/GIT/MidiGenesis-tmp/spec-handover/mg-4716/ green-direct.log gui (workspace, read-only, studio-song)) (revised by Phase 8: T036, J4716 B1)
- [x] T011 [US1] Keep the last open-call count in `MainWindow` behind a getter `openApiCallCount()` for MG-4666's indicator (no dependency on MG-4666) (evidence: C:/GIT/MidiGenesis-tmp/spec-handover/mg-4716/ green-direct.log gui (openApiCallCount))

**Checkpoint**: US1 complete and testable alone (T005-T007 green).

---

## Phase 4: User Story 2 - Records of different routes are never read as one set (Priority: P2)

**Goal**: the one pooling reader refuses mixed arms with `gen.arms_mixed`.

**Independent Test**: one API and one Claude Code record in `provider/claude-cli/calls.jsonl`; `studio proof-d record` fails
`gen.arms_mixed` naming both arms; a one-arm file gives today's output (quickstart scenario 8).

### Tests for User Story 2

- [x] T012 [P] [US2] In tests/cli/proof_d_record.cmake add a case that writes a calls.jsonl with one `mg.studio_cli_call/1` record and one `mg.studio_api_call/1` record and expects the command to fail with `gen.arms_mixed` and both arm names; keep the existing one-arm case unchanged (evidence: C:/GIT/MidiGenesis-tmp/spec-handover/mg-4716/ red-direct.log cli FAIL mixed arms, green-direct.log cli)

### Implementation for User Story 2

- [x] T013 [US2] In src/cli/studio/studio_proof_d.cpp call `ai::apiroute::checkArmsNotPooled(calls.value())` right after the read at :80 and before the per-row loop (schema check at :110); on failure return its code and message with the command's parse-refusal exit code (evidence: C:/GIT/MidiGenesis-tmp/spec-handover/mg-4716/ green-direct.log cli)
- [x] T014 [US2] Re-run the reader search of research.md R2 (`calls.jsonl`, `mg.studio_api_call`, `mg.studio_cli_call`, `"arm"`, `"route"` over src/) at the final merge revision and update the table in specs/4716-mg-4716-open-paid-calls-shown-on-reopen/research.md if a new reader appeared (evidence: C:/GIT/MidiGenesis-tmp/spec-handover/mg-4716/ research.md R2 re-run note)

**Checkpoint**: US2 complete and testable alone.

---

## Phase 5: User Story 3 - Each project has its own budget journal; the old one is kept (Priority: P2)

**Goal**: new reservations go to the project journal; the shared journal is only read; the limit stays studio-wide (OD-1).

**Independent Test**: planted shared journal with one settled and one held reservation; one mock send for project A; A's
journal holds the new reservation, the shared file is byte-identical with no `.quarantine`, and the held amount was counted
(quickstart scenarios 9-11).

### Tests for User Story 3

- [x] T015 [P] [US3] In tests/ai/budget/api_verb_route_check.cpp add case `project_journal`: shared journal with one settled and one held reservation; mock send for project A books in `projects/<A>/budget-journal.jsonl` and the open line carries `"journal": "project"`; shared file bytes unchanged and no `budget-journal.jsonl.quarantine`; projects A and B each send once and each journal holds only its own reservation (evidence: C:/GIT/MidiGenesis-tmp/spec-handover/mg-4716/ red-direct.log case project_journal, green-direct.log)
- [x] T016 [P] [US3] In tests/ai/budget/api_verb_route_check.cpp add case `limit_over_all_journals`: a cap that the request fits only without the held shared amount is refused with `journal.over_pot` before the open line and with 0 provider requests; an unreadable other journal refuses with `route.api.limit_unreadable`, 0 requests; `journalPathFor` returns the project path for `"journal": "project"`, the shared path when absent, none for another value (evidence: C:/GIT/MidiGenesis-tmp/spec-handover/mg-4716/ red-direct.log case limit_over_all_journals, green-direct.log)
- [x] T017 [P] [US3] In tests/ai/budget/budget_journal_check.cpp add a case for `readTotalsNoWrite`: same totals as `open` + `readOut` on a journal with a corrupt line, no `.quarantine` written, file bytes unchanged, `journal.not_found` for a missing file (evidence: C:/GIT/MidiGenesis-tmp/spec-handover/mg-4716/ red-direct.log read_totals_no_write FAILED, green-direct.log journal)

### Implementation for User Story 3

- [x] T018 [US3] Add `BudgetJournal::readTotalsNoWrite(path)` to include/midigenesis/ai/budget_journal.h and src/ai/budget_journal.cpp: the replay of `open` (src/ai/budget_journal.cpp:345-347) without the lock, the quarantine copy or file creation; a corrupt line's readable worst case still counts as held (evidence: C:/GIT/MidiGenesis-tmp/spec-handover/mg-4716/ green-direct.log journal)
- [x] T019 [US3] In `ApiVerbRoute::send` (src/ai/api_verb_route.cpp:326-341): open `projectDir(projectId) / "budget-journal.jsonl"` with the same wide header; hold a `platform::NamedProcessLock` named `"mg-claude-api-limit-" + sha256Hex(folder).substr(0, 16)` from the sum to the written reservation; `others` = settled + held + reserved of the shared journal and every other `projects/*/budget-journal.jsonl` via `readTotalsNoWrite` (missing = 0, unreadable = refuse `route.api.limit_unreadable`, lock timeout = `journal.lock_timeout`); pass `max(0, o_.capMicros - others)` as `potCapMicros`; all refusals before the open line, nothing sent (evidence: C:/GIT/MidiGenesis-tmp/spec-handover/mg-4716/ green-direct.log core:all)
- [x] T020 [US3] Write `"journal": "project"` on the open line (src/ai/api_verb_route.cpp:359-376) and add `journalPathFor(folder, openLine)` to include/midigenesis/ai/api_verb_route.h and src/ai/api_verb_route.cpp (contract §journalPathFor); add no settle call for older open calls (FR-009) (evidence: C:/GIT/MidiGenesis-tmp/spec-handover/mg-4716/ green-direct.log core:all)

**Checkpoint**: all three stories testable alone.

---

## Phase 6: Polish and cross-cutting

- [x] T021 Review every item of checklists/requirements.md and checklists/money.md against spec.md, plan.md and the contract; tick only items met, fix the spec or plan for the rest (spec gaps named in money.md CHK005, CHK024, CHK030), and report 100% ticked before /speckit-analyze is re-run (evidence: C:/GIT/MidiGenesis-tmp/spec-handover/mg-4716/ checklists money.md 34/34, requirements.md 16/16 ticked (count at implement start))
- [x] T022 [P] Report to the lead: the MG-4303 finding (earlier-sends list omits API route calls, src/workspace/private_present.cpp:155-180) and the open owner decisions OD-1 and OD-2
- [ ] T023 ~~Targeted tests (cycle-time rule 2) per quickstart.md through the tokens: `core.api_verb_route`, `test_api_verb_route`, `cli.proof_d_record`, the journal test, the studio and CLI suites (src/gui and src/cli changed) and `ctest --preset agent-ninja-product` (tests/ changed)~~ Not done as written: replaced by T038.
- [ ] T024 ~~Run /speckit-converge, write converge.md in specs/4716-mg-4716-open-paid-calls-shown-on-reopen/, and commit~~ Not done as written: replaced by T039 and T045.

---

## Dependencies and Execution Order

- Phase 1 (T001) -> Phase 2 (T002-T004) -> stories.
- US1 (T005-T011) needs T002-T004. US2 (T012-T014) needs only T001. US3 (T015-T020) needs T002.
- Inside a story: tests first and failing, then implementation. T008 before T009 before T010; T018 before T019 before T020.
- Polish (T021-T024) after the stories it covers; T021 before analyze, T024 last.

## Parallel Opportunities

- After Phase 2: T005, T006, T012, T015, T016 and T017 (test files or independent cases) together.
- US2 can run beside US1 entirely (different files: studio_proof_d.cpp, proof_d_record.cmake).
- T018 (budget_journal.cpp) beside T008-T009 (api_verb_route text, mainwindow.cpp).

## Implementation Strategy

1. MVP: Phase 1, Phase 2, US1. Stop and validate quickstart scenarios 1-7: the person sees possible charges at reopen.
2. US3 next (money records per project, limit unchanged, shared journal untouched), then US2.
3. Polish: checklists, finding to the lead, targeted tests, converge.

---

## Phase 7: Convergence

- [x] T025 Refuse a send with `route.api.limit_unreadable` (before the open line, nothing sent) when `claude-api/projects/` exists but cannot be listed, instead of counting the other project journals as zero, in src/ai/api_verb_route.cpp, with a case in tests/ai/budget/api_verb_route_check.cpp per FR-008 (contradicts) (evidence: C:/GIT/MidiGenesis-tmp/spec-handover/mg-4716/ red2-direct.log case limit_folder_unlistable, green3-direct.log core:all)
- [x] T026 Add a limit-lock wait to `Options` (include/midigenesis/ai/api_verb_route.h, 30 s by default) and a case in tests/ai/budget/api_verb_route_check.cpp that holds the named limit lock and expects `journal.lock_timeout`, 0 provider requests and no open line per FR-008 (partial) (evidence: C:/GIT/MidiGenesis-tmp/spec-handover/mg-4716/ red2-direct.log case limit_lock_timeout, green3-direct.log core:all)
- [x] T027 Fill `worstMicros`, `mock` and `journal` in `openCalls` (src/ai/api_verb_route.cpp) through the same line reader as `openCallsOf`, with an assertion in the `uncertain` case per T002 (partial) (evidence: C:/GIT/MidiGenesis-tmp/spec-handover/mg-4716/ red2-direct.log line 305, green3-direct.log core:all)

---

## Phase 8: Revision after J4716 and J4716b (outside judge and re-check, 2026-12-25)

**Purpose**: the revised spec (both 2026-12-25 revision sessions), plan Design 2, 4, 7, 8 and 9, the contract and quickstart rows
12-18 (`C:/GIT/MidiGenesis-tmp/research-r/J4716/report.md`, `report-b.md`). T001-T027 stay as done. Test-first: each test task
goes red against the branch for its own reason before its implementation task. Wrong-fix plants P1-P5 (report-b) and a plant
per new behaviour go to `C:/GIT/MidiGenesis-tmp/spec-handover/mg-4716-P*.patch`; logs to `spec-handover/mg-4716/`.

### Tests first

- [x] T028 [P] [US3] Extend `limitOverAllJournalsCase` in tests/ai/budget/api_verb_route_check.cpp (US3 AS4, quickstart 12, 15b): two sub-cases, one where only a settled (charged) amount in `projects/<project-B>/budget-journal.jsonl` pushes A's request over the cap and one where only a held amount there does; expect `journal.over_pot`, `p->seen.empty()` and no open line for A. Plants: the sum deleted; a sum of the shared journal plus A's own only; wrong fix P2 (the sum leaves out `settled`)
- [x] T029 [P] [US3] Add `limitLockScopeCase` to tests/ai/budget/api_verb_route_check.cpp (FR-008, quickstart 15a): with `Options::afterLimitSumForTest` set, a second thread's `NamedProcessLock(limitLockName(d)).acquire(false)` fails inside the seam (lock held between sum and reservation; wrong fix P3 releases it early); inside the scripted provider's `during` a second thread's acquire succeeds (lock free during the send; wrong fix P5 keeps it); keep `limitLockTimeoutCase` with its plant "lock wait ignored"
- [ ] T030 ~~[P] [US1] Add `openCallStatesCase` to tests/ai/budget/api_verb_route_check.cpp (Design 7, quickstart 14, 14a, 15, 16): with `failNextCloseForTest()`: (a) an answer with a known cost → group Booked; (b) a cancel → NoKnownOutcome; (c) a scripted HTTP 500 → NoKnownOutcome (wrong fix P1: any settle line = booked); (d) a scripted 429 → NoCharge; (e) a planted open line with a later `resend` line naming its id keeps group Held with `resentAt` = the resend's `at`; (f) a held line whose journal cannot be read stays Held and sets `folderUnreadable`; (g) `openCallsOf` writes nothing (hashes unchanged, no `.quarantine`)~~ Not done as written: the four groups and "unreadable stays Held" were replaced by T052, T062 and T063 (seven groups).
- [ ] T031 ~~[P] [US1] Extend `reopenNoticeTextCase` in tests/ai/budget/api_verb_route_check.cpp to the contract: four groups in order Held, NoKnownOutcome, Booked, NoCharge with their exact sentences; "still counts" and the amount only in Held and NoKnownOutcome; "They may have been charged." per group only when a call of that group is not a mock; ", sent again by you <time>" on a resent line; ", mock, never charged" on mock lines; 20 lines in all in group order, then "and N more"~~ Not done as written: the four groups were replaced by T052, T062 and T063 (seven groups).
- [x] T032 [US1] Rework `openCallsShownAtReopen` in tests/gui/test_api_verb_route.cpp (US1 AS5-AS6, quickstart 7, 14, 17, 17a, 18): a send through the transport with `failNextCloseForTest()`, then reopen (Booked group, no "still counts" for it); keep the killed-child case (Held); New Song with a call planted for the new song's id (notice shown); the "studio-song" key rule tested through the key derivation with an empty id and the song-file case (no workspace with an empty id can be made; wrong fix P4 passes the raw id); a `.mgproj` opened by `openProject` with no workspace; a window built with `workspaceRecoveryPrompt` false, a status message already shown, and calls of each group: no notice sink call, the earlier message kept and "N Claude API request(s) with no known outcome" appended with N = Held + NoKnownOutcome; 0 provider requests after each restart; files unchanged (Reworded 2026-12-26 after the second reading; the New Song part is met by T073 and plant P34; for the next reader.)
- [x] T033 [US1] Name the existing cases that open the shared journal (`api_verb_route_check.cpp` :138, :165, :273 at b2732d09d5; moved to the project journal in T008-T015) in a comment per case, and assert that the shared `d / "budget-journal.jsonl"` does not exist after each send (Design 8, J4716 H9)

### Implementation

- [ ] T034 ~~[US1] In include/midigenesis/ai/api_verb_route.h add `enum class OpenCallGroup { Held, NoKnownOutcome, Booked, NoCharge };`, `OpenCallGroup group = OpenCallGroup::Held;` and `std::int64_t resentAt = -1;` to `OpenCall`; in src/ai/api_verb_route.cpp `openCallsOf` reads `resend` lines into `resentAt` and, per journal from `journalPathFor`, reads the bytes once and maps each line's `reservation` state from `journalRequestDetails`: reserved/dispatched → Held; uncertain → NoKnownOutcome; charged → Booked; rate_limited/spend_refused/not_sent → NoCharge; not found or unreadable → Held (unreadable also sets `folderUnreadable`) (T030)~~ Not done as written: the four groups were replaced by T052, T062 and T063 (seven groups).
- [ ] T035 ~~[US1] In src/ai/api_verb_route.cpp `reopenNoticeText` writes the contract's four groups, order, resent mark, mock wording and per-group charge sentence (T031); add `std::size_t unknownOutcomeCount(const OpenCallsRead&)` (Held + NoKnownOutcome). The wording status is recorded in the contract (lead wording for the owner to confirm); no hand-written marks in converge.md~~ Not done as written: the four groups were replaced by T052, T062 and T063 (seven groups).
- [x] T036 [US1] In src/gui/mainwindow.cpp add `verbApiProjectId()` (the document's workspace service `info().id.str()`, "studio-song" only when empty); `showOpenApiCalls()` uses it at the end of `afterSongAttached()` and after `openProject` with no workspace; `openApiCallCount()` returns `unknownOutcomeCount`; with `!opt_.workspaceRecoveryPrompt` it appends (after the current status message, separated by two spaces) "%n Claude API request(s) with no known outcome for this song; see the record before sending again." or, with 0 such calls, the unreadable sentence that applies, and shows no box (T032)
- [x] T037 [US3] In src/ai/api_verb_route.cpp `sendImpl` hold the limit lock in an `std::optional<platform::NamedProcessLock>`, call `Options::afterLimitSumForTest` (new `std::function<void()>` in include/midigenesis/ai/api_verb_route.h, empty by default) between the sum and `reserveAndDispatch`, and reset the lock right after the open line is written (MG-4776 T011), before the provider send (T029, J4716b N2) (Reworded 2026-12-26; for the next reader.)

### Polish

- [x] T038 (Log: gate 9, MG-1807 run 20261227T051050Z at 609765cd20, the product guards and every test named here passed; the note at the end is from before.) Targeted tests through the tokens (cycle-time rule 2): `core.api_verb_route`, `backlog.cap_0078.ac01_allow_keyed_resend_only_idempotency`, `core.budget_journal_faults`, `test_api_verb_route`, `cli.proof_d_record`, the studio (`test_*`) and ai area tests and `ctest --preset agent-ninja-product`; the reopen user-path test with a kill and restart: zero sends, the notice shown once per opening Open: no `agent-ninja-product` log; the build token refuses the full build an agent would need, so the integration builder's pre-gate check covers it.
- [x] T039 Run /speckit-converge through the Skill tool and implement anything it appends
- [x] T040 Renew the generated lists (tests/test-audit.tsv via `mg_repo_check test-census` and `test-audit --write`) in a separate last commit

**Dependencies (Phase 8)**: T028-T033 first (T028-T031 and T033 in one file, T032 in another). T034 after T030; T035 after T031 and T034; T036 after T032 and T035; T037 after T029. T038 after T034-T037; T039 after T038; T040 last.

## Phase 9: Convergence

- [x] T041 Extend the no-question window case of `openCallsShownAtReopen` in tests/gui/test_api_verb_route.cpp with a no-known-outcome call (cancelled send) and a no-charge call (429) beside the held and booked ones (count = held + no known outcome), and a song with 0 such calls whose journal cannot be read (the unreadable sentence appended, no box) per FR-001 (partial)
- [ ] T042 ~~In `MainWindow::showOpenApiCalls` (src/gui/mainwindow.cpp) append the contract's own sentence "Some lines could not be read." for unreadable lines in a window that asks no questions per FR-001 (contradicts)~~ Not done as written: its sentence was replaced by MG-4776's damaged-line sentences.
- [x] T043 In `ApiVerbRoute::sendImpl` (src/ai/api_verb_route.cpp) create the project folder only after the room check and the reservation decision, so that a refused send leaves no empty folder, with an assertion in `limitOverAllJournalsCase` per FR-008 (partial)
- [x] T044 Name in src/ai/api_verb_route.cpp that the other journals' settled + held + reserved equals their kappa sum only because the route's header has kappa 1, and refuse `route.api.limit_unreadable` for a journal whose header says otherwise, per FR-008 (partial)
- [x] T045 Remove the hand-written specs/4716-mg-4716-open-paid-calls-shown-on-reopen/converge.md (d0bd9fd54a, with its wording marks); the convergence record is the Convergence phases this Skill appends to tasks.md, per T035 and T039 (contradicts)

Evidence for T028-T037, T039 and T041-T044 (2026-12-25, tree w-4716): red at 8439f0ab77 before the implementation
(C:/GIT/MidiGenesis-tmp/spec-handover/mg-4716/w/red-tests.log; limit_other_project_parts was already green there, a guard, red under
plant P2), green at 3f3c5a8f05 (w/green3-tests.log: api_verb_route_check all and keyed_resend, test_api_verb_route 10/10,
budget_journal_faults, proof_d_record), and the plants P1-P19, each red for its own failure and restored
(w/plants-summary.md, w/plant-P*.log, patches spec-handover/mg-4716-JP*.patch). T039: the Skill appended Phase 9 (T041-T045).

## Phase 10: Third revision after research's JPEND G-code and the lead's ruling 329 (2026-12-25)

Source: `C:/GIT/MidiGenesis-tmp/research-r/JPEND/G-code.md`; spec Clarifications "third revision", plan item 7, contract
`reopenNoticeText`. Tests first: each must go red against e00b044c7c with its own failure before T052-T055.

- [ ] T046 ~~[P] [US1] In tests/gui/test_api_verb_route.cpp add a case: a `hold_open` child keeps the song open for writing, a second window opens it read-only; the box text MUST NOT contain "The studio closed" and MUST contain "These requests may still be running in another window."; nothing is sent (G-code 1)~~ Not done as written: the other-window flag and its sentence were replaced by T058, T063 and T064.
- [ ] T047 ~~[P] [US1] In tests/ai/budget/api_verb_route_check.cpp change the missing-journal-file case (open_call_states, around :824-832) to expect group NotInRecord, "Their cost isn't in the spending record, so it isn't counted against your cost limit." and no "still counts"; add an entry-not-found case with the same expectation (G-code 2a)~~ Not done as written: its sentences were replaced by T058, T063 and T064.
- [ ] T048 ~~[P] [US1] In tests/ai/budget/api_verb_route_check.cpp reopen_notice_text: a notice with only a Booked call has the title "Claude API requests whose record wasn't closed" and no "no known outcome"; a RecordUnreadable call says "The spending record can't be read. No paid request is sent until it can." and no "still counts" (G-code 2b, 2c)~~ Not done as written: its sentences were replaced by T058, T063 and T064.
- [x] T049 [P] [US1] In tests/ai/budget/api_verb_route_check.cpp open_call_states: a `resend` line whose new open line was never written gives `resentAt == -1` and no "sent again by you"; with the new open line it gives the resend's time (G-code 2d)
- [x] T050 [P] [US3] In tests/ai/budget/api_verb_route_check.cpp add case `limit_exists_error`: another project's journal whose existence check reports an error (POSIX: a project folder with mode 000; Windows: the test seam `Options::journalExistsErrorForTest` naming that path) makes the send refuse with `route.api.limit_unreadable` and 0 provider calls; `BudgetJournal::readTotalsNoWrite` gives `journal.unreadable` there (G-code 3, FR-008)
- [x] T051 [US2] In tests/ai/budget/api_verb_route_check.cpp limit_lock_scope: a second thread sends in `afterReservationForTest`; the two calls get different call numbers. MG-4776 (63cc421281) owns the fix; keep the test here only if it passes on this branch, otherwise name it in the report and leave it to MG-4776 (G-code 4)
- [ ] T052 ~~[US1] In include/midigenesis/ai/api_verb_route.h and src/ai/api_verb_route.cpp add the groups NotInRecord and RecordUnreadable ("data-model.md: not found (or the journal file known not to exist) → NotInRecord; journal unreadable (its existence check failing included) → RecordUnreadable"), the order Held, NoKnownOutcome, NotInRecord, RecordUnreadable, Booked, NoCharge, the single title, `reopenNoticeText(read, songOpenElsewhere)` with the other-window held sentences, and `resentAt` only when the new call's open line exists; `unknownOutcomeCount` counts the four unknown groups~~ Not done as written: its group sentences were replaced by T058, T063 and T064.
- [x] T053 [US3] In src/ai/budget_journal.cpp (`readTotalsNoWrite`, around :793) and the limit sum in src/ai/api_verb_route.cpp use the error-code form of `exists`: an error is `journal.unreadable` and refuses with `route.api.limit_unreadable`, never zero; add `Options::journalExistsErrorForTest`
- [ ] T054 ~~[US1] In src/gui/mainwindow.cpp `showOpenApiCalls` pass `songOpenElsewhere` (the song was attached read-only because another window holds its write lock) to `reopenNoticeText`~~ Not done as written: the other-window flag was dropped by T058.
- [x] T055 [P] Describe the reopen notice (its six groups, that nothing is sent again) and the per-song budget journal with the studio-wide cost limit in docs/guides/privacy-security.md and docs/guides/ai-composer.md (G-code 7)
- [ ] T056 ~~Plants P20-P25 as patches in C:/GIT/MidiGenesis-tmp/spec-handover/: P20 held wording ignores songOpenElsewhere (T046), P21 not found back to Held (T047), P22 old title (T048), P23 resend mark without the new open line (T049), P24 existence error counted as zero (T050), P25 RecordUnreadable keeps "still counts" (T048); each red with its own failure, then restored; logs in spec-handover/mg-4716/w/~~ Not done as written: P20 was redefined by T060.

## Phase 11: Fourth revision after research's RECHECK and the lead's ruling 377 (2026-12-26)

Source: `C:/GIT/MidiGenesis-tmp/research-r/RECHECK/MG-4716.md`; spec session 2026-12-26; plan item 7; contract. T046's
other-window expectation and T054's flag are replaced by T057-T059. MG-4716 joins only together with MG-4776.

- [ ] T057 ~~[P] [US1] In tests/ai/budget/api_verb_route_check.cpp and tests/gui/test_api_verb_route.cpp expect the one held sentence "These requests for this song were started, and nothing shows how they ended. The studio may have stopped while they were being sent, or they may still be running in another window." in every window (the writable reopen and the read-only second window), never "The studio closed"; and the not-in-record sentence "Their cost isn't in the spending record under their own entry. If a new cost record was started, it counts them at their highest possible cost; otherwise they aren't counted against your cost limit."~~ Not done as written: its held sentence was replaced by T064.
- [ ] T058 ~~[US1] In include/midigenesis/ai/api_verb_route.h, src/ai/api_verb_route.cpp and src/gui/mainwindow.cpp drop `songOpenElsewhere`: `reopenNoticeText(const OpenCallsRead&)` with the ruling 377 held sentence and the new not-in-record sentence~~ Not done as written: its signature and sentences were replaced by T063 and T064.
- [ ] T059 ~~[P] In docs/guides/privacy-security.md replace "still on its way when the studio closed (or, when another window has the song open, perhaps still running there)" with "started, with nothing that shows how they ended (the studio may have stopped, or they may still be running in another window)"~~ Not done as written: the guide holds the later wording of T064.
- [x] T060 Plant P20 becomes "the held sentence back to the OD-2 one" (C:/GIT/MidiGenesis-tmp/spec-handover/mg-4716/w/work/plants.py); run P11 and P20-P25, each red with its own failure, then restored
- [x] T061 Merge MG-4776 (feat/mg-4776-call-log-damage at the newest sha from agent a69b862eb00070fd6) into feat/mg-4716-open-calls in one merge commit; resolve per C:/GIT/MidiGenesis-tmp/spec-handover/mg-4716/join-note-4716-4776.md; then build mg_core_tests and mg_studio_tests and run core.api_verb_route, core.shared_log, test_api_verb_route, test_mg4207_session_record and T051's `limit_lock_numbers`; logs in spec-handover/mg-4716/w/
- [x] T062 [US1] RECHECK small 1 and 2 (lead's order): group EntryDamaged (reservation not found in a journal with a damaged line: "An amount may still count against your cost limit.") and the can't-be-read sentence naming the file and stopping only the AI verbs' Claude API sends, in include/midigenesis/ai/api_verb_route.h and src/ai/api_verb_route.cpp, with tests in tests/ai/budget/api_verb_route_check.cpp (case open_call_damaged_entry, reopen_notice_text) and plants P26 (EntryDamaged back to NotInRecord) and P27 (file name dropped)
- [x] T063 [US1] RECHECK c (lead's order), in src/ai/api_verb_route.cpp and tests/ai/budget/api_verb_route_check.cpp: (1) an entry belongs to a call only when it names that call's request (case open_call_other_request); (2) not-in-record sentence "their cost may not count"; (3) calls.jsonl gone and the cost record damaged or unreadable: named and refused (cases record_missing_bad_costs, record_missing_cut_line); (4) the newest 20 listed, every group named, "and N older ones"; plants P28-P31
- [ ] T064 ~~[US1] RECHECK c 5, 7-12 (lead's order) in src/ai/api_verb_route.cpp, tests/ai/budget/api_verb_route_check.cpp, tests/gui/test_api_verb_route.cpp and docs/guides/privacy-security.md: held sentence "...they may still be running in this or another window, or their end couldn't be saved." (lead wording for the owner's list); ", highest possible cost X USD" on not-in-record, entry-damaged and unreadable lines; missing-record way on "No request for this song is sent through the Claude API until you put the file back or make an empty one."; unreadable record "Close other programs that use it, or put it back from a backup."; an unknown journal value is NotInRecord (research small 3); booked real calls "Their cost counts against your cost limit."; the limit lock name ignores letter case (research small 6)~~ Not done as written: its "not in record" for an unknown journal value was replaced by T066 ("entry can't be read").
- [x] T065 [US1] FR-011, RECHECK c 6 (open): requests the budget journal holds as reserved, dispatched or uncertain without an open line in calls.jsonl are named (the contract's unlisted sentence: "The spending record holds an amount for 1 request that this song's record of Claude API requests doesn't list. It may have been sent, and its amount still counts against your cost limit. The studio will not send it again by itself. Check your Claude account.", and its form for several requests) and the highest such number feeds nextCallNumber, in src/ai/api_verb_route.cpp; RECHECK c 13 is left to the first resend door (none in src): resendRefusal must read the cost record before any resend is offered

## Phase 12: Fifth revision and research f (2026-12-26)

Every box above is reopened (lead's order): a box is ticked again only from the joint build's logs in
`C:/GIT/MidiGenesis-tmp/spec-handover/mg-4716/w/`.

- [x] T066 [US1] FR-011, FR-002: RECHECK f code in src/ai/api_verb_route.cpp, tests/ai/budget/api_verb_route_check.cpp and tests/gui/test_api_verb_route.cpp: the unlisted-requests sentence of the contract (one and several requests; the amount counts; the studio won't resend), an unknown `journal` value as EntryDamaged, the number after an empty record checked as "api-call-2" in the record_missing cases, "from the AI verbs" in the missing-record way on, "An older copy leaves out later costs; compare it with your Claude account." after both backup sentences, the GUI file case expecting ", highest possible cost 0.0200 USD"
- [x] T067 Record in the join note C:/GIT/MidiGenesis-tmp/spec-handover/mg-4716/join-note-4716-4776.md that the 03:51 build left a 0-byte build/windows-msvc-ninja/tests/test_api_verb_route_autogen/include_Release/test_api_verb_route.moc (a moc start that failed while the error windows showed), so mg_studio_tests failed to link; the cause was a raw string that moc misread, fixed in 95b1f1469c (as the join note says) (Reworded 2026-12-26 after the first reading; for the next reader.)
- [x] T068 Joint build of mg_core_tests, mg_studio_tests, mg_qt_tests, midigenesis_studio_core, midigenesis_studio, mg_budget_journal_check and test_api_verb_route under the build token (-j 5); then, only once C:/GIT/MidiGenesis-tmp/launcher-ready.txt exists, ctest through the test token (-j 8, --timeout 900, offscreen) for core.api_verb_route, core.shared_log, test_api_verb_route, test_mg4207_session_record, test_mg4048_verb_reply_refused, test_verb_reply_kept, backlog.cap_0078.ac01*, cli.proof_d_record, keyed_resend and budget_journal; log joint-ctest.log
- [x] T069 Plants P11 and P20-P33 from C:/GIT/MidiGenesis-tmp/spec-handover/mg-4716/w/work/plants.py, each red with its own failure through ctest and restored, each build taking and returning its own build token; log plants-run.log and plants-summary.md
- [x] T070 Renew the generated lists (ctest --show-only=json-v1, mg_repo_check test-census, test-audit --write) as the last separate commit


## Phase 13: Convergence

Run of /speckit-converge on 94211d72a5, after the independent reader's judge-4716-4776.md. T071-T074 record repairs already
built, each with its log, for the second reader; T075-T078 are the reader's smaller points 6a, 6b, 6e and 6f, still unbuilt.

- [x] T071 Mark the open line of a request sent for a song with no stored folder (`no_stored_song`, the new-song window) and list such open calls from every project folder at every opening, tagged ", for a new song that wasn't stored" (owner's list), never sent again per FR-001, FR-004, ruling 450 (missing; built in 202a6e0dfa; tests core.api_verb_route open_call_no_stored_song, test_api_verb_route noStoredSongCallShownAtEveryOpening; logs joint-ctest.log, killtest.log; plants N1, N1b)
- [x] T072 Make the journal name in the notice from the paths alone (`journalNameUnder`), never asking the disk, with tests for a "?" folder, a folder over 32,767 characters and a journal on another drive per FR-001, reader 4 (contradicts; built in 5adc242637 and 94211d72a5; plant N4)
- [x] T073 Plant a call for New Song (T032): a request of the new-song window killed during the send, shown at a New Song opening with 0 provider calls per T032, US1/AC8 (partial; built in 202a6e0dfa; plant P34)
- [x] T074 Re-cut plants P5, P6 and P8 to the current lines and run them through ctest per T069 (partial; plants-run.log, plants-summary.md)
- [x] T075 Show the status-line count again after `restoreState` in a window that asks no questions started with `--workspace`, as MG-4114 does for a failed opening per FR-001, CHK039 (partial; judge 6f: mainwindow.cpp:172-180, studio_shell.cpp:2229 and 2275)
- [x] T076 Read calls.jsonl again when the unlisted count is above 0, so that a send in another window of the same song isn't named as an unlisted request per FR-011, T065 (partial; judge 6a)
- [x] T077 Test that the limit lock's name ignores letter case per Clarifications (fourth revision, c 12) (partial; judge 6e)
- [x] T078 Name in the spec that the unlisted check and the number check read only the songs' journals, or read the older shared journal too per FR-011 (partial; judge 6b; a spec change: lead's call)
