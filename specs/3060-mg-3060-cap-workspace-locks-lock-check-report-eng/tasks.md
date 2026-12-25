# Tasks: Lock check report flags a channel-only change (MG-3060)

**Input**: specs/3060-mg-3060-cap-workspace-locks-lock-check-report-eng/ (spec, plan, research, data-model, contracts/channel-lock.md, quickstart)

**Tests**: requested (SC-001..SC-003). Feature test regex: `^backlog\.mg_3060\.` (also rerun unchanged: `^cli\.locks_before_saving_function$`, `^cli\.locks_before_saving_commands$`, `^core\.locked_bars_workspace$`)

**Splits**: none.

## Phase 1: Setup

- [ ] T001 Read src/orchestration/lock_check.cpp (`trackPart` ~280, `enteringChanges` ~216, `valuesInForce`, `trackHeardOtherwise` ~443), include/midigenesis/orchestration/lock_check.h, the Track fields in include/midigenesis/core/score.h, and tests/core_standalone/locks_before_saving_check.cpp:126 (the substring the existing test matches)

## Phase 2: Foundational

- [ ] T002 Declare `struct SettingChange { std::string setting, before, after; }` and `std::vector<SettingChange> settingChanges(const Track& was, const Track& now)` in include/midigenesis/orchestration/lock_check.h and implement it in src/orchestration/lock_check.cpp: order "channel, program, muted, solo, role, engine, group, name, source route, controllers"; channel shown 1..16 (stored + 1); booleans on/off; name quoted; source route "port P channel C" (both 1-based) or "none"; controllers "N to M events" when the control lists differ; empty when equal

## Phase 3: User Story 1 - locked track channel named (P1)

**Independent test**: `backlog.mg_3060.ac01_locked_track_channel_flagged`.

- [ ] T003 [US1] In `trackPart` (src/orchestration/lock_check.cpp), when the locked track is present and no bars changed, keep "its settings would change" inside the parentheses and append ": " + the `settingChanges` list joined with ", " after the closing parenthesis; texts for a gone track or changed bars unchanged
- [ ] T004 [US1] Create tests/core_standalone/channel_lock_check.cpp mode `locked`: planted song with a locked bass (channel index 1, program 33) and a melody; channel-only change to index 2 is refused by `checkLocksBeforeSaving` with code `locks.refused` and text containing "track 'Bass' is locked (its settings would change): channel 2 to 3"; channel and program change contains ": channel 2 to 3, program 33 to 34"; no change passes; the channel-only change passes `orch::lockViolations` with the exemption "track:Bass" (the person changed the lock itself); prints `channel_lock_check: OK locked`

## Phase 4: User Story 2 - channel entering locked bars (P1)

**Independent test**: `backlog.mg_3060.ac01_channel_entering_locked_bars_flagged`.

- [ ] T005 [US2] In `enteringChanges` (src/orchestration/lock_check.cpp), after the controller names, append "channel" when `was.channel != now->channel`, inside the existing `kRegionControls` gate and only for tracks that sound in the lock
- [ ] T006 [US2] Mode `entering` in tests/core_standalone/channel_lock_check.cpp: a locked section "Chorus" at bar 9 and an unlocked bass with notes there; a channel-only change is refused with text containing "track 'Bass' would enter bar 9 with another channel" by both `checkLocksBeforeSaving` and `checkHeardAsBefore`; `trackHeardOtherwise(current, incoming with another channel)` is true; a second unlocked track with no notes in bars 9+ changes channel and passes; a region lock without controller protection does not flag the change; prints `channel_lock_check: OK entering`

## Phase 5: Planted rejection

- [ ] T007 Mode `planted` in tests/core_standalone/channel_lock_check.cpp: (a) a test-local channel-blind check (the real check run on copies whose channels are set equal first) passes the channel-only change, and the oracle "a channel-only change is refused and names channel" fails on it; (b) a report whose `settingChanges` list names "program" for a channel-only change fails the oracle "every named setting differs"; both rejected, the real check accepted; prints `channel_lock_check: OK planted`

## Phase 6: Registration and polish

- [ ] T008 Register in tests/cli/CMakeLists.txt after `locks_before_saving_check` (~826): `mg_test_program(mg_core_tests channel_lock_check "${CMAKE_CURRENT_SOURCE_DIR}/core_standalone/channel_lock_check.cpp")`, link mg_core, `mg_apply_flags`, tests `backlog.mg_3060.ac01_locked_track_channel_flagged` (locked), `backlog.mg_3060.ac01_channel_entering_locked_bars_flagged` (entering), `backlog.mg_3060.ac01_planted_channel_blind_check_rejected` (planted), each PASS_REGULAR_EXPRESSION `channel_lock_check: OK <mode>`
- [ ] T009 Add honesty-reasons and core-step-dropped rows if the core filter drops the new tests; re-configure, build through the build token; run `ctest -R "^backlog\.mg_3060\.|^cli\.locks_before_saving_function$|^cli\.locks_before_saving_commands$|^core\.locked_bars_workspace$"`; if an existing test changes a channel inside locked bars and expected a pass, stop and report it to the lead as a finding (the new rule would refuse an edit that test calls allowed); never edit that gated test

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009.

## Parallel opportunities

None: both product edits are in one source file and all modes in one test file.

## Implementation strategy

MVP: T002-T004 (the locked-track channel named), then the entering-bars rule, then the planted cases.
