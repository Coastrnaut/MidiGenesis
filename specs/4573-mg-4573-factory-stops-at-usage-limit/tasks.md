# Tasks: The song factory stops at its usage limit before the next paid song (MG-4573)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/factory-usage-headroom.md, quickstart.md
**Tests**: required (spec §Tests and planted faults); each red test is written and seen failing on today's code first.

## Phase 1: Setup

- [X] T001 Register `cli.factory_usage_headroom` in tests/cli/CMakeLists.txt beside `cli.factory_auto_usage` (same fake Claude program, MG_WS_EXE, offscreen, TIMEOUT 600) (log: MidiGenesis-tmp/t1-build-logs/t4.log, passed)
- [X] T002 [P] Register `core.factory_usage_estimate` in tests/core/CMakeLists.txt beside `core.factory_run` (mg_core_tests) (log: t1.log, passed)

## Phase 2: Foundational

- [X] T003 (log: t1.log core.factory_usage_estimate passed) Add optional arm field `usage_points_per_song` ("number 0.1..100; absent = no planned estimate") to `Arm` in include/midigenesis/ai/factory.h and to the allowed keys and checks in src/ai/factory/factory_spec.cpp:43; it enters the plan hash
- [X] T004 [P] (logs: t1.log; red with planted-4573-unsettled-counted, spec-handover/4573-plants-run-2026-12-24/round-D.txt) Red test tests/core_standalone/factory_usage_estimate_check.cpp: settled records of 4 and 3 points give 4; an unsettled record and a 0 or negative use are left out; another arm label is left out; no record and no arm field give "none"

## Phase 3: User Story 1 - No song starts that the usage left cannot finish (P1)

**Independent test**: `cli.factory_usage_headroom` at 93% five-hour, 4-point estimate, limit 95: 0 sends for cell 3; at 85%: 1 send.

- [X] T005 [US1] (logs: t4.log passed; red with planted-4573-figure-only, round-A.txt) Red test tests/cli/factory/test_factory_usage_headroom.cpp over `midigenesis_ws factory run --auto-usage --jobs 1` with the fake program: two settled 4-point cells, then the planted 93% reading; expects exit 4, no attempt folder for cell 3, one `usage_headroom` event; NOT case 85% sends cell 3; seen failing on today's figure-only check
- [ ] T006 [US1] (reopened 2026-12-25, research recheck fault 8: written for the removed weekly code and the old words; superseded by T015-T020 and Phase 7) (log: t4.log; the count of two going songs is checked in core.factory_usage_estimate, t1.log) Same test: weekly 97% with a 4-point weekly estimate stops with `factory.usage_headroom_weekly`; `--jobs 2` with one going song counts two estimates
- [X] T006a [US1] (log: t4.log) Same test (FR-008): no option of `factory run|rerun` starts cell 3 at 93%; the usage lists no override flag
- [X] T007 [US1] (logs: t4.log; red with planted-4573-send-after-pause, round-E.txt) Same test: `--wait-for-reset` with the fake reset poll waits and then sends cell 3 once; kill after the pause and run again gives 0 sends for cell 3
- [X] T008 [US1] (log: t1.log) Implement `usageEstimate(run, arm)` in src/ai/factory/factory_run.cpp beside `spendSoFar` (:522) per data-model.md
- [ ] T009 [US1] (reopened 2026-12-25, research recheck fault 8: written for the removed weekly code and the old words; superseded by T015-T020 and Phase 7) (log: t4.log) In `gate()` after `checkUsage` (src/ai/factory/factory_run.cpp:1071) refuse when figure + estimate x (1 + going sends) >= limit; codes `factory.usage_headroom_five_hour` (paused) and `factory.usage_headroom_weekly` (stopped); with `canWait` go through `reachLimit`

## Phase 4: User Story 2 - The person reads why (P1)

**Independent test**: the line in the output, `factory status` and the Run page.

- [ ] T010 [US2] (reopened 2026-12-25, research recheck fault 8: written for the removed weekly code and the old words; superseded by T015-T020 and Phase 7) (log: t4.log) Message function in src/ai/factory/factory_run.cpp: "<window> usage F% + about E points for one song (the largest use of one song so far) would pass the limit L%; cell N was not started; nothing was sent"; "no estimate yet" in the status when there is none; used for haltMessage and the event note
- [ ] T011 [US2] Red test tests/gui/test_factory_run_page_usage_headroom.cpp (`gui.factory_run_page_usage_headroom`, offscreen, through the MG-4572 runner once it lands): the Run page shows the text of T010; register it in tests/qt/CMakeLists.txt
- [X] T012 [US2] (log: t4.log) `factory status` prints the same line: assert in tests/cli/factory/test_factory_usage_headroom.cpp

## Phase 5: Polish

- [X] T013 [P] (log: t1.log docs.factory_usage_headroom_text passed) Paragraph (FR-007) in docs/cli/README.md, section "Song factory: automatic usage readings (MG-3769)"; `docs.factory_usage_headroom_text` (new) checks the sentence
- [X] T014 (log: t1-build-logs/final-targeted.log cli.factory_usage_headroom, core.factory_usage_estimate, cli.factory_reset_wait passed; reset-wait4.log core.factory_reset_wait, core.factory_usage_estimate, core.factory_run passed; auto-usage3.log cli.factory_auto_usage passed) Run the targeted tests and `cli.factory_auto_usage`, `cli.factory_reset_wait`, `core.factory_run` (unchanged below the limit, FR-006)

## Dependencies

T001-T004 first; T005-T007 (red) before T008-T009; US2 after T009. T004 and T013 are parallel.

## Implementation strategy

MVP: US1 (the refusal). US2 adds the wording in three places. Part F (MG-4562, MG-4574, MG-4462) lands with it on one gate.

## Phase 6: Convergence

- [ ] T015 Remove the weekly headroom branch and `factory.usage_headroom_weekly` from `usageHeadroom` (src/ai/factory/factory_run.cpp:656-658) and the weekly estimate (`UsageEstimate::weekly`, include/midigenesis/ai/factory.h:441, factory_run.cpp:625, :629, the `estimate_weekly=` event note at :1269); a song starts while the weekly figure is below 100% per FR-001, FR-003 (contradicts)
- [ ] T016 In `usageEstimate` divide each song's five-hour rise by the average number of this run folder's songs going while it ran (sum of the overlap in seconds of every record that is not refused, its own included, a record without `ended_at` still going, divided by its own length; length 0 gives no estimate) per FR-002, SC-004 (partial)
- [ ] T017 In `usageEstimate` count a before reading only when `read_at <= started_at` and at most 300 s older, and an after reading only when `read_at >= ended_at`; otherwise the song gives no estimate per FR-002 (partial)
- [ ] T018 In `gate()` (factory_run.cpp:1264-1274), when the next song fits with no other song going but not beside the going ones, start nothing, wait for one of the run's own songs to end (worker outside the start lock, one `usage_wait_own` event per wait), read again and check again; no pause or stop per FR-003, US1/AC5 (contradicts)
- [ ] T019 When the estimate alone reaches the pause limit, pause at once also with `--wait-for-reset` (no `reachHeadroom`), with the text that one song needs more than the whole limit per FR-003 (missing)
- [ ] T020 Message text: "five-hour usage F% + at most E points for one song (the largest use of one song so far) would reach or pass the limit L%" (the arm's figure keeps "about ... the planned use of one song") per FR-004, US2/AC1 (partial)
- [ ] T021 tests/core_standalone/factory_usage_estimate_check.cpp: records with started_at/ended_at/read_at; drop the weekly estimate checks; add 8 overlapping songs of rise 4 giving 0.5 and 90% + 0.5 x 8 with limit 95 sent; a before reading over 300 s old and an after reading before the end give no estimate; fits-alone verdict with songs going; whole-limit verdict per FR-002, FR-003, SC-004 (partial)
- [ ] T022 tests/cli/factory/test_factory_usage_headroom.cpp: the weekly 97% case is sent (no exit 5, no `factory.usage_headroom_weekly`); new message wording; a `--wait-for-reset` case with an estimate over the whole limit pauses at once per FR-001, FR-003, FR-004, SC-004 (contradicts)
- [ ] T023 docs/cli/README.md, section "Song factory: automatic usage readings (MG-3769)": five-hour only, the division by the songs going, the week stops only at 100%, one code, the new example wording; tests/docs/promise_texts/promise_texts.cmake `factory_usage_headroom_text` expects the new sentences and refuses `factory.usage_headroom_weekly` per FR-007 (contradicts)
- [ ] T024 Planted faults with red logs in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4573/: no division by the songs going; the weekly branch put back; reading times not checked; the halt kept for "fits alone" per spec §Tests and planted faults (missing)

## Phase 7: Convergence

- [ ] T025 Add `RunOptions::usageFull(notBefore)` and `CliStudioRoute::readUsageFull(notBefore)`: a shared reading without a five-hour figure or read before `notBefore` counts as none in `look()` (beside amendment 001's and MG-4858's rules); set it in src/cli_ws/factory_host.cpp per FR-001, FR-002, plan second amendment 1 (missing)
- [ ] T026 In `gate()`, after MG-4858's hold block: a reading with no five-hour figure or read before `lastEnded` (this runner's last real end; put-backs don't count) asks `usageFull(lastEnded)` once and checks it again; none: paused `factory.usage_unknown` "no five-hour usage figure could be read before cell N; this song was not sent" per FR-001 (contradicts)
- [ ] T027 After the send: a reply reading without a five-hour figure (not a refusal) is followed by `usageFull(ended)` as `usage_after`; with no reply reading `usageFull(ended)` replaces `usage()` per FR-002 (contradicts)
- [ ] T028 `usageEstimate`: a record with no `ended_at` and a `recovery.json` with `recovered_at` is going until `recovered_at` per FR-002 (missing)
- [ ] T029 Check the whole limit before `if (canWait && figureLimit)` so a figure of 96 with an estimate of 96 pauses at once per FR-003 (partial)
- [ ] T030 Texts: "about ... (the largest share of one song so far; other programs on this login may be in it)", "cell N was not started; this song was not sent", the whole-limit sentence, the wait sentence printed once per wait per FR-003, FR-004 (contradicts)
- [ ] T031 tests/cli/factory/test_factory_usage_headroom.cpp: exit 4 with `factory.cap` where cells stay open; songs 1-2 with `slow:400` and `ended_at > started_at`; `--jobs 2`: the later song starts at or after the earlier one's end, the wait line printed; a case with the shared reading on and a reply stream with only a `seven_day` event: 93% with a 4-point song, 0 sends; whole limit at a figure of 96 with `--wait-for-reset` and no `reset_wait` event per FR-001, FR-003, SC-001 (partial)
- [ ] T032 tests/core_standalone/factory_usage_estimate_check.cpp: a song with no end and a `recovery.json` beside a later 4-point song gives 4, not 2; new texts per FR-002, FR-004 (missing)
- [ ] T033 tests/cli/factory/test_factory_auto_usage.cpp MG-3929 AC-6: one usage report per song after it, `usage_after` with a five-hour figure (ruling 356) per FR-002 (contradicts)
- [ ] T034 docs/cli/README.md and the promise check: the full reading, "this song was not sent", "about", one `usage_wait_own` event per waiting worker and wait; stale comments in include/midigenesis/ai/factory.h and tests/cli/CMakeLists.txt per FR-007 (partial)
- [ ] T035 Plants in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4573/: the weekly-only reading answers the check; no full report after the reply; `recovered_at` not read; whole limit after the figure wait per spec §Tests and planted faults (missing)
