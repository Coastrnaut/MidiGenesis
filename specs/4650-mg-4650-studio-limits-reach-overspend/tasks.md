# Tasks: The person's spending limits reach the song's stored spending (MG-4650)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/song-span-check.md, quickstart.md
**Tests**: required (red first). Each test task comes before its code task and names its CTest name. A task box is ticked only
from its log in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4650/ (tick rule, owner 12-26). Plants are patches in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4650/plants/, written and never run without the owner's yes.
**Builds**: only in turn by C:/GIT/MidiGenesis-tmp/BUILD-ORDER.md, named targets (mg_core_tests, mg_studio_tests), -j by its rules.

## Phase 1: Setup

- [x] T001 Create C:/GIT/MidiGenesis-tmp/spec-handover/mg-4650/ and C:/GIT/MidiGenesis-tmp/spec-handover/mg-4650/plants/; record the base (feat/mg-5239-paid-client 69dca78e4a) and the branch tip in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4650/base.txt

## Phase 2: Foundational (the span in the ledger's types)

- [x] T002 Add struct SongSpan (labelPrefix "studio " 1..16 printable bytes; way "claude" or "local_compatible"; maxRequests,
  maxTotalTokens, maxCostMicros with "0 = no limit; same ranges as BudgetLimitValues"; currency "1..8 bytes"; requestsPlace,
  tokensPlace, costPlace "plain words, at most 96 bytes each"), `std::optional<SongSpan> span` in ReservationRequest and in
  BudgetBinding, and the codes ws.budget.song_exceeded / ws.budget.song_cost_unknown in include/midigenesis/workspace/provider_budget.h
  (declarations only; existing callers compile unchanged)

## Phase 3: User Story 1 - A restart doesn't reset the person's limits (P1) MVP

**Goal**: the person's limits hold against the song's studio total since the newest renewal, per way.
**Independent test**: planted earlier periods; a request that fits the window but not the song is refused, nothing inserted.

### Tests (red first)

- [x] T003 [US1] Core cases in tests/core_standalone/budget_limits_check.cpp, registered in tests/orchestration/CMakeLists.txt:
  backlog.mg_4650.core_restart_requests, core_restart_tokens, core_restart_cost (two earlier "studio " periods, a new one; one
  request over each limit refused with ws.budget.song_exceeded and nothing inserted; one that fits is admitted),
  core_renewal_start (a budget.renewed after them: only later rows plus still-open reservations count), core_no_renewal_all,
  core_open_rows_count, core_unknown_cost_refuses (ws.budget.song_cost_unknown), core_other_way_free (local rows don't count for
  Claude and the reverse; old "claude" rows and "claude:pp_..." rows both count), core_old_labels (the "studio <second>Z" form),
  core_check_same_verdict (check() gives reserve()'s verdict, inserts nothing), core_two_windows_race (20 runs, two threads, room
  for one: never two reserved; SC-003), core_many_periods_time (1,000 planted periods, one reservation under 1 s; SC-006),
  core_no_span_unchanged (no span: admitted as today), core_adopted_span (a reservation built by reservationFor ahead of an
  explicit send carries the span and is refused over the limit: FR-011). Log the red run in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4650/red-core.log
- [x] T004 [US1] Window cases in tests/gui/test_mg4650_song_limits.cpp, registered in tests/qt/CMakeLists.txt (offscreen, MOCK
  adapter, stand-in on 127.0.0.1, invented keys): backlog.mg_4650.window_restart_refused (send up to the limit, close, reopen the
  song: the first request refused, stand-in count unchanged, sentence names the song's total and the page),
  window_own_period_rows (a request that fits after a restart is sent; each window's rows stay in its own period, FR-003; two
  windows of one song at once are covered by core_two_windows_race, since the project lock opens a second window read-only),
  window_renewal_counts_after, window_local_own_count. Log the red run in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4650/red-window.log
- [x] T005 [P] [US1] Plants: p01-record-only.patch (the window passes no span: FR-001), p02-refusal-reserves.patch (inserts before
  refusing: FR-002), p03-own-period-only.patch (sums only the window's own period: FR-003/FR-006), p05-no-lock.patch (sums in a
  read before the write transaction: FR-005), p06-renewal-ignored.patch (FR-006), p10-way-ignored.patch (FR-010),
  p11-adopted-no-span.patch (reservationFor drops the span: FR-011), in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4650/plants/

### Implementation

- [x] T006 [US1] Span admission in src/workspace/provider_budget.cpp: inside reserve() and check(), after admitAll, sum the counted
  rows (research R2/R3: budgets whose label starts with the prefix, rows of the span's way, created after the newest budget.renewed
  of such a budget or still open, charged by attemptCharge) and refuse per contract §Ledger; validate the span
  (ws.budget.text / ws.budget.limits); nothing inserted on a refusal
- [x] T007 [US1] Decorator in src/workspace/provider_budget.cpp: reservationFor copies binding_.span; reserve's refusal mapping sends
  ws.budget.song_exceeded / song_cost_unknown to budget.persistent_refused (LimitExceeded) with the ledger's sentence unchanged
- [x] T008 [US1] Window in src/gui/mainwindow.cpp enterInSongRecord: span from o.budget (maxRequests, maxTotalTokens, maxCost to
  micros rounded down), its places, the chain's way and the currency; the window's own period stays record-only
- [x] T009 [US1] Green run of T003/T004 logged in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4650/green-us1.log

## Phase 4: User Story 2 - A ledger that can't be read is never zero (P1)

- [x] T010 [US2] Core case backlog.mg_4650.core_unreadable_refuses (a store whose read of attempts or events fails: reserve returns
  the error, nothing inserted) and window case backlog.mg_4650.window_unreadable_between_sends (US2 AS2) and
  window_free_request_goes (US2 AS3: Claude at this computer's address is not paid, so the window passes no span); red run in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4650/red-us2.log
- [x] T011 [P] [US2] Plant p04-unreadable-zero.patch (a failed read counts as an empty list: FR-004) in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4650/plants/
- [x] T012 [US2] Any gap found by T010 fixed in src/workspace/provider_budget.cpp (no catch that counts zero); green in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4650/green-us2.log

## Phase 5: User Story 3 - The record names the profile (P2)

- [x] T013 [US3] Window case backlog.mg_4650.window_rows_name_profile (one send: the attempt and audit rows name
  "claude:pp_" + 16 hex; with no model, "claude"); red run in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4650/red-us3.log
- [x] T014 [P] [US3] Plant p07-kind-only.patch (FR-007) in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4650/plants/
- [x] T015 [US3] src/gui/mainwindow.cpp: binding and audit providerProfile = "<kind>:" + deriveProfileId(kind, origin, model) when
  derivable, else "<kind>" ("at most 64 bytes (existing rule)"); green in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4650/green-us3.log

## Phase 6: Polish & cross-cutting

- [x] T016 FR-012: limitReachedText's earlier-cost sentence without "or open the studio again to start a new count" in
  src/ai/keys/budget.cpp, and every test that expects the old words updated; plant p12-restart-advice.patch
- [x] T017 FR-013: the span bound only for a paid destination in src/qt/provider_factory.cpp (with
  include/midigenesis/qt/provider_factory.h); backlog.mg_4735.* run unchanged and green; plant p13-free-span.patch (span for every
  destination) turns backlog.mg_4650.window_free_request_goes red
- [x] T023 [US1] Red first (FR-014, FR-015, FR-016; rulings 480 and 481): core cases backlog.mg_4650.core_old_history_not_counted
  (weeks of rows before the kept moment, limit 50 requests: the first request goes), core_new_count_this_song (the person's Start a
  new count stored in the song frees what came before, once; an agent may not; another song's ledger is unchanged; a clock behind
  it refuses), core_open_before_start_counts, core_refusal_names_way (the page, "raise it there" and the button's name),
  core_count_unreadable_refused, core_clock_behind_refused; window cases backlog.mg_4650.window_old_song_first_request_goes,
  window_new_count_button (opening the page starts nothing; the sentence of what it does stands beside it; one press makes room
  once), window_damaged_count_refused, window_clock_behind_refused, window_scope_words, window_lower_limit_no_room,
  window_same_limit_no_room (the page's "Use these limits" again), window_raise_limit_room, window_new_count_this_song_only (two
  songs of one install: the press in one leaves the other refused); red log $H/red-limits-moment.log
- [x] T024 [US1] Implement FR-014/FR-015/FR-016: SongSpan::countFrom (the kept first-check moment per way beside the person's
  settings, written once when missing, never moved by a limit); ProviderBudgetLedger::startNewSongCount (a person only; one
  `budget.count_restarted` event of the window's period) counted by the song's total like a renewal; the refusal sentences; the
  button and its sentence on both pages, acting on the window's own song and window count; green log $H/green-limits-moment.log
- [x] T018 docs/guides/ai-composer.md: the restart sentence holds for songs with a workspace; known limits (no workspace, test
  batches, no renewal action) named
- [x] T019 Words: every new or changed sentence (plan.md §Owner texts 1-4) in C:/GIT/MidiGenesis-tmp/closeout/words-ad7e-g12.md
  (when shown, words, before)
- [x] T020 (2026-12-30, from the log: gate MG-1807 run 20261230T185651Z at 25f1369be9, C:/GIT/MidiGenesis-tmp/evidence-backup-g29/test-product.log, sha256 53407c28ef, "100% tests passed out of 6134" on the product tier: backlog.mg_4650.*, backlog.mg_4735.* and test_mg4650_song_limits no. 1956 Passed; area: tests/workspace 94 of 94, tests/orchestration 66 of 66, tests/qt 2056 of 2058; not run: fullsong.fsc_qualify_local, skipped, and test_workspace_archive_large, label full) Targeted tests: the feature's cases, the workspace/orchestration and qt area tests, backlog.mg_4735.*, through the test
  token with the NOT-OUTSIDE-THE-GATE.txt pattern and the key-store list excluded; `ctest --preset agent-ninja-product` (tests/
  and CMake changed); log in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4650/targeted.log, and the left-out tests named
- [x] T025 The part's user path with a kill (cycle-time rule 2(d)): backlog.mg_4650.window_kill_and_restart, a separate studio
  process sends 2 requests under a limit of 2 and is killed after the second is stored; a new window on the same song sends
  nothing on opening, counts both requests once, refuses the next before sending, and sends again only after Start a new
  count; log in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4650/
- [x] T021 speckit-converge through the Skill tool; implement anything it appends
- [x] T022 (`closeout/box-verdicts-g14.md`, outside reader at b8af58b861: lists commit e0f9d1cc16 after every MG-4650 commit, no MG-4650 file changed after it; the list checks green in gate 14, MG-1807 run 20261228T230637Z) Renew the generated lists in a separate last commit

## Dependencies

T001 → T002 → (T003, T004, T005) → T006 → T007 → T008 → T009 → US2 (T010-T012) and US3 (T013-T015) → T016-T022.
US2 and US3 need US1's span types; they are independent of each other.

## Parallel opportunities

T005, T011, T014 (plants, separate files) beside the tests; T018/T019 (docs and words) beside any build.

## Implementation strategy

MVP is US1 (the restart fault). US2 hardens it; US3 is the record's naming. One build per turn of BUILD-ORDER.md covers all
targets touched so far.

## For the reader: test expectations changed after a run

- ff49539395, after the first green run: `backlog.mg_4650.window_renewal_counts_after` and
  `window_old_song_first_request_goes` now open the song again (restart) before the refused request. Without it the window's
  own count (2 of 2, 3 of 3) refused first with `budget.requests`, so the song's refusal was never reached. The expected
  sentence is unchanged ("since the renewal of"; `budget.persistent_refused` with "choose Start a new count beside it").
- 2a9d2dd577, found by the first green build (not a test change): `writeCountFile` returned `Status{}`, which does not compile;
  now `okStatus()`.
- 1b700148f4: the damaged time in `window_unreadable_between_sends` has 24 characters, as the table's CHECK needs (the red run stopped
  at the UPDATE instead of at the product's refusal).
- Before any run (a8c5760abc, written with the tests): the window tests open the song again before a song refusal, and the last
  check of `window_new_count_button` and `window_new_count_this_song_only` ("once") accepts any `budget.` refusal, because
  after the new count the window's own count and the song's are full at the same request and either may refuse first.
- Not a test change: the targeted area run found MG-4735's `pages_say_what_counts` red, because this feature's scope text said
  "since it opened" where MG-4735 checks "since this window opened". The product text went back to MG-4735's words; MG-4735's test
  is unchanged.
- Other features' tests changed by FR-007 (found by the targeted area run): `test_mg4280_compose_limits` (recordBeforeAndAfter) and
  `test_mg4287_every_send_booked` (statusCheckEntered, connectionTestEntered) compared the attempt row's profile with the bare kind
  ("claude", "local-compatible"); FR-007 makes it "<kind>:<profile id>" when the id can be derived, as it can there, so they now
  check the "<kind>:pp_" start. Nothing else in them changed.
- Second targeted run (C:/GIT/MidiGenesis-tmp/spec-handover/mg-4650/targeted-rest2.log): with the "<kind>:pp_" check,
  recordBeforeAndAfter was red on its local way, because Generate > Compose with the local model checked the limits before
  the chain knew its model; the code was fixed (src/gui/mainwindow.cpp), the test is unchanged. The converge tests
  window_params_new_count and window_new_count_no_song were red on their set-up, not on the product's sentences: the
  Provider parameters page is greyed out until a Claude model is connected (MG-588), so both now connect one first (its own
  request limit set high), and the window with no song sends through the Composer session as MG-4287's no-song tests do (its
  AI song flow request did not reach the test's MOCK). Their expected sentences are unchanged. build.studio_own_profile was red
  on the count file's place when no settings file is named; it now uses the profile's folder (src/qt/provider_parameters.cpp).
- Wording round A39-A44 (C:/GIT/MidiGenesis-tmp/closeout/wording-gate-12.md; red: wording-red.log, 13 tests red on their own
  sentence; green: wording-green.log): the sentence checks of test_mg4650_song_limits, test_mg4735_one_count and
  shared_spend_count_check now expect the new words (the counts of the song and this window; "since this window opened or since
  its newest new count"), and new checks were added (A39 in budget_limits_check unknownCostCase, A40 clockBehindRefused, A43
  paramsNewCount). backlog.mg_4650.core_refusal_names_way (wayOutCase) was green before the round and red after it: it expected
  "raise it there" also when the price is unknown, which A39 removes; it now expects "Enter a price, or remove the limit, in the
  Provider studio (Cost and budget)" for that case, and the other three cases are unchanged.
- Logs: C:/GIT/MidiGenesis-tmp/spec-handover/mg-4650/red-run-4650-4649.log, green-run-4650-4649.log (first, 5 red),
  green-run2-4650-4649.log, green-run3-4650-4649.log (71 of 71).

- Log names (outside reading of 12-28): the tasks name planned logs; the runs went into combined logs of MG-4650 and MG-4649 in
  C:/GIT/MidiGenesis-tmp/spec-handover/mg-4650/. red-core.log, red-window.log, red-us2.log, red-us3.log = red-run-4650-4649.log
  (build red-build-4650-4649.log); green-us1.log, green-us2.log, green-us3.log = green-run-4650-4649.log, green-run2-… and
  green-run3-4650-4649.log (71 of 71; build green-build-4650-4649.log); red-limits-moment.log and green-limits-moment.log
  (rulings 480 and 481) = the runs in targeted-rest2.log and rerun-rest2.log; targeted.log = targeted-now.log, targeted-rest.log,
  targeted-rest2.log and rerun-rest2.log; wording-red.log and wording-green2.log as named (A39-A44); the outside reading of 12-28
  (rulings 483-485, findings 1-9): red3-build.log, red3-run.log, green4-build.log, green4-run.log.
- The two red `visualhost` rows in targeted-now.log (visualhost.probe_refuses_relative, visualhost.render_missing_package) say
  "exit code no such file or directory": the midigenesis_visualhost program was not built in that tree yet (it was built at
  04:56, BUILD-ORDER entry 11). They are not from this work; they passed in the later runs once it was built.
- Written after the code, so green only (guards): window_rows_profile_fallback (T013, finding of 12-28), and as before
  window_free_request_goes, both window_kill_and_restart, window_params_new_count, window_new_count_no_song.
- Outside reading of 12-28, the green run: green4-run.log first had window_read_only_nothing_paid red with provider.live_refused.
  The window kept a chain built before the song was opened read-only (its key did not change), so the request reached the
  adapter and only MG_NO_LIVE_CALLS stopped it. Fixed in the code (c03dbef3c3: a read-only song has its own chain key); the test
  is unchanged; the rerun is in green4-run.log (113 of 113; builds green4-build.log, green4b-build.log). Area run: area4-run.log
  (1,996 of 1,997; test_held_folder upgradeCopy(0.5 s) red on its timing, green alone in guards5-run.log).
- Converge of 12-28 (Phase 8), written after the code, so green only (guards): T028 window_read_only_free_goes and the T029 check
  in core_read_only (guards5-run.log, guards5b-run.log; builds guards5-build.log, guards5b-build.log). T028's paid half uses
  Check status, not the Models panel's connection test: that test reaches only a model on this computer (its button is off with
  Claude), which the free half covers (f5715bee74). Plants p31 and p32 name them.

## Phase 7: Convergence

- [x] T026 List the two failure sentences of Start a new count ("The song's record cannot be opened (<reason>). Nothing was changed." and "The song's record cannot be written (<reason>). Nothing was changed.", src/gui/mainwindow.cpp startNewSongCount) in C:/GIT/MidiGenesis-tmp/closeout/words-ad7e-g12.md per FR-009 (partial)
- [x] T027 Add window cases backlog.mg_4650.window_params_new_count (the AI settings "Provider parameters" button paramsNewCount in the settings window of a song refused by its total: its sentence stands beside it before the press, one press makes room once, the page then shows "A new count of this song started at <time> UTC.") and backlog.mg_4650.window_new_count_no_song (a window without a stored song: the press changes nothing and the page says "No song with a stored record is open in this window, ...") in tests/gui/test_mg4650_song_limits.cpp, registered in tests/qt/CMakeLists.txt, per FR-016 and the edge case "Start a new count with no song" (partial)

## Phase 8: Convergence

- [x] T028 Add window case backlog.mg_4650.window_read_only_free_goes in tests/gui/test_mg4650_song_limits.cpp (registered in tests/qt/CMakeLists.txt): in the second window, which has the song open read-only, a request to Claude at this computer's address (127.0.0.1, not paid per request) is sent, and the connection test is not refused with budget.song_read_only, per FR-017 (partial)
- [x] T029 Add a check to the core part backlog.mg_4650.core_read_only in tests/core_standalone/shared_spend_count_check.cpp: a refusal (LimitExceeded) whose message names the count file's full path leaves an attempt record whose limitText says "song-limit-count.txt beside the studio settings" and holds no folder of the path, per FR-018 and SC-005 (partial)

## Phase 9: Second reading of 12-28 (findings 12-14, CHK004)

- [x] T030 Red first: window cases backlog.mg_4650.window_read_only_after_no_song_verbs (AI verbs session kept with no song, then a song opened read-only, then Ask, Prepare, Send: 0 requests, nothing held, the panel names why), window_read_only_held_connection (a song-flow connection kept while the window had no song folder, so its song could still be written, sends nothing once the held song is opened there read-only; the song flow and Compose too; then the refusal's way out walked as it names it: that window closed, this one closed too, the studio started again and the song opened, which sends and is counted; finding 15) and window_read_only_new_count_words; the words of finding 14 in core_read_only and window_read_only_nothing_paid; red log C:/GIT/MidiGenesis-tmp/spec-handover/mg-4650/red6-run.log
- [x] T031 Finding 12: openSongKey() (src/gui/ai_connection.cpp) answers "read-only <id>" for a read-only song; every paid connection of the window asks before each request whether the song shown is read-only here (ProviderChainOptions::songReadOnlyNow, BudgetedProvider::setSongReadOnlyNow, src/gui/mainwindow.cpp); green log C:/GIT/MidiGenesis-tmp/spec-handover/mg-4650/green6-run.log
- [x] T032 Finding 13: the AI verbs panel shows the reason the Claude API route keeps (VerbRoute::unavailable, src/gui/ai_verb_panel.cpp); green log as T031
- [x] T033 (`closeout/box-verdicts-g14.md`, outside reader at b8af58b861: the words equal A48 and A44 of wording-gate-12.md, owner decisions 473 and 476; backlog.mg_4650.window_read_only_new_count_words, core_read_only, window_read_only_nothing_paid, window_read_only_held_connection and window_read_only_after_no_song_verbs green in gate 14, MG-1807 run 20261228T230637Z) Finding 14: the read-only sentence true for every cause (A48), Start a new count in a read-only window says so, the guide's two sentences (A44); the words in C:/GIT/MidiGenesis-tmp/closeout/words-ad7e-g12.md and wording-gate-12.md; green log as T031
- [x] T034 CHK004: spec.md says how an uncertain request counts (Edge Cases); read only

Note for the reader (12-28, 09:25 EST), in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4650/: red6-run.log (6 run, 5 red: four on
their own check, window_read_only_held_connection among them with provider.live_refused: the kept connection reached the adapter,
finding 12 itself; window_read_only_after_no_song_verbs only on its missing cost limit) and red6b-run.log (that case after its
set-up fix 47f5349f2c, red on its own check: 1 request sent by Ask); green6-run.log
(118 of 118 at w-4783 a3e773d45a, which holds 989ba18381: window_read_only_held_connection's second half had attached a second song
to a window that already had one and was repaired, its first half, the one that was red, unchanged) and green6b-run.log;
area6-run.log (1997 selected: 1994 passed, 1 skipped (fullsong.fsc_qualify_local), 2 red: core.mcp_usability_standalone and core.mcp_authoring_standalone red only because test-temp's lane
folders had been emptied to free disk; area6b-run.log after the folders were made again: both pass). test_held_folder passes in
area6 with its repair bd267aefa5. T033's tests are green in green6; its guide sentences are text for the reader. T020 stays open:
the build token refuses a full build outside an integ-* or perf-* folder, so `agent-ninja-product` is left to the integration
build and the gate.

Third reading of 12-28 (findings 15 and 16), repaired in 97751902c6: the refusal's way out, the guide (with the damaged song and
File > Restore Backup as New Workspace), the contract, the spec clarification, the two tests that quote the words, and
window_read_only_held_connection walking the way out; test_held_folder shortHolds got upgradeCopy's bounded second try. Only a
syntax check here (C:/GIT/MidiGenesis-tmp/spec-handover/mg-4650/syntax7.log); built and run in slot-4 with the candidate. T033
waits for a reader to see this repair.
