# Safety Checklist: A missing Claude Code program gives the right reason

**Purpose**: Requirements-quality review of the guard, check order, no-resend, owner-wording and test-validity requirements
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

**Ownership**: `[x]` means an outside reviewer judged the requirement text satisfactory; it does not mean the work is done. Every box is left open for that reviewer (lead 2026-12-26).

## Guard not weakened

- [ ] CHK001 - Do the requirements state that every present non-stand-in program under `MG_NO_LIVE_CALLS=1` is still refused with `provider.live_refused`? [Completeness, Spec §FR-004, Story 2]
- [ ] CHK002 - Is "missing" defined narrowly enough that no present file (folder, link to a file, locked file) can bypass the guard? [Clarity, Spec §Assumptions, Plan D2]
- [ ] CHK003 - Is the folder case specified with its expected reason under the guard? [Edge Case, Spec Story 2 scenario 3]
- [ ] CHK004 - Is it stated why moving the check earlier cannot allow a live call (a missing file cannot start)? [Rationale, Plan §Constitution Check]

## Check order

- [ ] CHK005 - Is the required order (missing check, then the guard, unreadable, changed-program and flags checks) stated for both start paths? [Consistency, Spec §FR-001, §FR-003, Plan D1]
- [ ] CHK006 - Are both start paths named, so neither can keep the old order? [Completeness, Spec §Clarifications]
- [ ] CHK007 - Is the file disappearing between the check and the start covered? [Edge Case, Spec §Edge Cases]

## No resend, no state

- [ ] CHK008 - Is it required that a missing-program refusal records no program hash, help report or version? [Completeness, Spec §FR-005]
- [ ] CHK009 - Is it required that nothing is retried or resent by itself, in a single song and in a batch or factory run? [Coverage, Spec §FR-005, §Edge Cases]
- [ ] CHK010 - Is the program's return after an update specified (normal checks, nothing left over)? [Recovery, Spec Story 1 scenario 4]

## Owner wording

- [ ] CHK011 - Does the spec use only an existing sentence on this branch and keep the new sentence and code for the owner branch? [Consistency, Spec §FR-002, §Clarifications]
- [ ] CHK012 - Is the existing sentence true for a missing file? [Clarity, Spec §FR-002]
- [ ] CHK013 - Is it stated that the owner branch changes only the code and sentence, not the order? [Scope, Spec §FR-002]
- [ ] CHK014 - Is the log text required to be free of secrets? [Security, Spec §FR-006]

## Test validity

- [ ] CHK015 - Is the gap test's check defined so that it would be red on today's order (the guard sentence present)? [Measurability, Spec §FR-007, Plan §Tests]
- [ ] CHK016 - Are plants named for each path and for the folder case, each with its expected red? [Coverage, Plan §Tests and plants]
- [ ] CHK017 - Is SC-003 (20 of 20 runs) measurable through CTest only, without running the tool by hand? [Measurability, Spec §SC-003, Plan §Quickstart]
- [ ] CHK018 - Is the test required to work only in its own temporary folder? [Safety, Plan §Constitution Check]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
