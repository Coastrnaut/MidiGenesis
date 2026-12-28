# Money Safety Checklist: A role's tool loop keeps its time budget

**Purpose**: Requirements quality for the money safety of the loop time budget (unit tests for the English of spec, plan and
contract; not for the code)
**Created**: 2026-12-28
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/loop-time-budget.md)

**Ownership**: `[x]` means an outside reader judged the item met in the requirements, named with source and sha in writing
(C:/GIT/MidiGenesis-tmp/TICK-RULE.md). The builder ticks no box. `/speckit-implement` reads these markers and changes none.

## Requirement Completeness

- [x] CHK001 Is it stated that no request is sent once the loop's time is at or over its budget, with "at" included? [Completeness, Spec §FR-002, US1 AS3]
- [x] CHK002 Is the moment the loop's time starts defined (the first request sent in this run, not the run's start, the loop's record or the song's opening)? [Completeness, Spec §FR-005, Contract §Refusal]
- [x] CHK003 Is it stated that turns replayed from the song's record count no time, and that a loop that only replays is never refused for time? [Completeness, Spec §FR-005, US2 AS2]
- [x] CHK004 Is the default budget defined (one request's time times the turns of the loop) and its relation to the token budget's construction named? [Completeness, Spec §FR-001]
- [x] CHK005 Is the case with no time set at all (one request's time 0 or less, loop budget 0) defined, and does the spec or plan say it means no time check rather than a refusal of every second turn? [Gap, Research §R3, Data model]
- [x] CHK006 Is it stated that the proposals staged before a time refusal are kept? [Completeness, Spec §FR-003, SC-003]
- [x] CHK007 Is it stated what the inner provider sees on a refusal (not called at all)? [Completeness, Contract §Refusal]

## Requirement Clarity

- [x] CHK008 Is "the loop's time" one defined quantity (elapsed since the first send, clipped at zero) used the same way in spec, data model and contract? [Clarity, Spec §FR-002, §FR-008]
- [x] CHK009 Is "one late answer never stops a loop" distinguished clearly from the whole-loop budget, so a reader can't take maxMillis of one request as the stop rule? [Clarity, Spec §FR-004]
- [x] CHK010 Is the refusal code (budget.time) and its kind (a limit, failed before sending) stated, so the existing limit path and the durable records treat the turn as not sent? [Clarity, Contract §Refusal, Research §R5]
- [x] CHK011 Is the order of the guard's checks (cancelled, tools changed, calls, tokens, time) stated, and is the reason named when several are spent at once? [Clarity, Spec §Edge Cases, Contract]

## Requirement Consistency

- [x] CHK012 Does the corrected clarification (first run: role offline and named; resumed run: stop at the role) agree with FR-003, FR-007, US3 and the contract's "The role's end"? [Consistency, Spec §Clarifications, §FR-003]
- [x] CHK013 Is US3's title and independent test ("waits for the person") consistent with a first run, in which the role goes offline and the run goes on? [Conflict, Spec §US3]
- [x] CHK014 Does FR-006's "stays open in the record" agree with the plan's statement that the durable loop records don't change (the refused turn stays sendable)? [Consistency, Spec §FR-006, Plan §Storage]
- [x] CHK015 Do the spec's Edge Case "model on this computer" and FR-007's paid-only Resume words agree on when "paid requests" is said? [Consistency, Spec §Edge Cases, §FR-007]

## Acceptance Criteria Quality

- [x] CHK016 Can SC-001 (zero further requests after a refusal) be measured from the fake provider's count alone? [Measurability, Spec §SC-001]
- [x] CHK017 Is SC-002 ("the same turns as before this feature") tied to a named baseline (the existing late-answer test, the MG-4765 tests)? [Measurability, Spec §SC-002, Quickstart §3]
- [x] CHK018 Does SC-004 (reopen sends nothing, one Resume sends again) name which run kind it covers (resumed run)? [Clarity, Spec §SC-004]
- [x] CHK019 Does SC-005 list a plant for every behaviour FR, with "no check" and "the check against one request's time" named? [Completeness, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK020 Are the clock going backwards, the saturating product and a budget larger than any run covered by requirements? [Coverage, Spec §FR-008, §Edge Cases]
- [x] CHK021 Is the turn already sent when the time runs out covered (its answer kept, only the next send refused)? [Coverage, Spec §Edge Cases]
- [x] CHK022 Is the in-memory loop (no record in the song) covered: where its time starts and how it ends? [Coverage, Spec §Clarifications Q2, §FR-005]
- [x] CHK023 Is it stated that a Resume's new time budget is a full one, worked out at the Resume, and that time before the Resume doesn't reduce it? [Coverage, Spec §FR-006, Clarifications Q3]

## No Resend and Words

- [x] CHK024 Is it stated that a loop stopped by time never goes on by itself (reopen, restart, a later start), only by the person's Resume? [Completeness, Spec §FR-006]
- [x] CHK025 Do the refusal words name that the role's time ran out and that nothing more was sent, and do the resumed-stop words name the role, the kept run and, for a paid model, that Resume sends paid requests? [Completeness, Spec §FR-007, Contract §Composer stop sentence]
- [x] CHK026 Are the elapsed and limit figures in the words given a defined format (minutes and seconds)? [Clarity, Research §R6]
- [x] CHK027 Is it stated that the new words go to the words file for the owner's yes before they join? [Dependency, Spec §Assumptions]

## Dependencies and Assumptions

- [x] CHK028 Is AC-2 (a role loop's store that can't be opened, toolloop.store_unavailable) named out of scope with where it goes (MG-4454 or right after)? [Assumption, Spec §Assumptions, Research §R8]
- [x] CHK029 Is the test-only clock seam described as empty in the product, so the product keeps the steady clock? [Assumption, Plan §Complexity, Data model]
- [x] CHK030 Are the passed features whose behaviour this must keep (MG-832 late answers, MG-4735 offline roles, MG-4765 ruling 412) named? [Dependency, Research §R5, Quickstart §3]
