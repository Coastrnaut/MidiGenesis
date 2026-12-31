# Research: A role's tool loop keeps its time budget

## R1. Where the check lives
- **Decision**: in LoopBudgetGuard::send, after the cancel, tools, call and token checks and before the request is sent.
- **Rationale**: every turn of a role's loop, durable or in memory, passes the guard; replayed turns of a durable loop don't (they
  come from the record), so they cost no time without extra code (FR-005).
- **Alternatives**: in the durable loop (ws::DurableToolLoop): misses in-memory loops; in the coordinator between roles: too late,
  a loop sends several turns inside one role.

## R2. Where the time starts
- **Decision**: the clock at the start of the guard's first send in this run (before the inner send). Refusals that send nothing
  don't set it. A guard is made per loop per run, so a Resume gets a new start and a full budget (clarification 3).
- **Rationale**: matches "the time since the loop's first request" and "replayed turns count no time"; the app being closed is never
  measured.

## R3. The default budget
- **Decision**: maxLoopMillis 0 = maxMillis x turns of this loop, saturating at INT64_MAX. When maxMillis is 0 or less as well, the
  loop has no time check (0 x turns would refuse every second turn of a loop that set no time at all). A negative maxLoopMillis
  counts as 0.
- **Rationale**: same construction as the token budget (maxOutputTokens x turns); FR-001.

## R4. The comparison
- **Decision**: refuse when elapsed >= budget, with elapsed = max(0, now - first) (FR-002, FR-008).
- **Rationale**: "at or over" in the acceptance; a clock that goes back gives no extra time and no negative arithmetic.

## R5. How the refusal ends the role
- **Decision**: LimitExceeded, code `budget.time`, no HTTP status (failedBeforeSending true). failureCode gives kFallbackBudget;
  limitText gives the message, which MG-4735 lists for an offline role; noAnswerFromModel is true, so a resumed run stops at the
  role (coordinator.cpp leavesRoleOpen, ruling 412).
- **Alternatives**: stopping a first run at the role: a new behaviour for all limits, outside this feature (clarification 1).

## R6. Words
- **Decision**: refusal message: "the role's time for this run is used up (<elapsed> since its first request, limit <limit>);
  nothing more was sent". Durations as "N min M s" (below a minute: "M s").
  Resumed stop sentence: "Stopped at <role>: its time for this run ran out. Nothing more was sent and the run is kept." plus, for
  a model paid per request, " Resume interrupted run sends paid requests again, with new time." and otherwise " Choose Resume
  interrupted run to go on, with new time."
- All go to closeout/words-ad7e-g12.md for the owner's yes.

## R7. Testing without waiting
- **Decision**: core tests use ProviderBudget::nowMs (existing, as role_late_answer_kept_check does). The window test uses a new
  optional clock: SessionConfig::roleClockMs, set by ComposerSessionService::setRoleClock (empty in the product).
- **Alternatives**: real waiting (20 minutes per case); lowering maxMillis in the studio (not a setting today).

## R8. Out of scope
- AC-2 (store that can't be opened, toolloop.store_unavailable): MG-4454 or directly after it (research note 2026-12-25).
