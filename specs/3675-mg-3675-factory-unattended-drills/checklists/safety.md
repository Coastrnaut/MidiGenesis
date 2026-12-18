# Safety Requirements Checklist: Song factory unattended-readiness safeguards (MG-3675)

**Purpose**: Unit tests for the ownership, consent, budget, recovery and quiet-window requirements
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

Ownership note: `[x]` means the reviewer judged the requirement text satisfies the item; it does not mean code is done.

## Requirement Completeness

- [x] CHK001 Are the steps at which a runner must prove ownership (send, heartbeat, lock removal) all named? [Completeness, Spec §FR-002]
- [x] CHK002 Is the outcome for the losing runner of a stale-claim race (code, sends) stated? [Completeness, Spec §FR-001]
- [x] CHK003 Are all four consent staleness reasons listed with the code and run effect? [Completeness, Spec §FR-003]
- [x] CHK004 Are the fields added to the budget receipt by settlement defined? [Completeness, Spec §FR-004, Key Entities]

## Requirement Clarity

- [x] CHK005 Is the consent age limit quantified with a default and an allowed range? [Clarity, Spec §FR-003]
- [x] CHK006 Is "fresh" for a usage reading defined without whole-second wall times? [Clarity, Spec §FR-010]
- [x] CHK007 Is the time format of the quiet-window log lines specified? [Clarity, Spec §FR-007]

## Requirement Consistency

- [x] CHK008 Do the typed-in reading rules of FR-004 (never settles) and FR-010 (freshness by sequence) agree on what pauses the run? [Consistency, Spec §FR-004, §FR-010]
- [x] CHK009 Is the code for a changed arm, pool, sheet or guide consistent between the acceptance scenarios and FR-003? [Consistency, Spec §US2/AC3]

## Scenario and Edge Case Coverage

- [x] CHK010 Are requirements stated for a lock or consent file written before this feature (no epoch, no binary hash)? [Edge Case, Spec §Edge Cases]
- [x] CHK011 Is the behavior of calls already running when a runner is superseded specified? [Coverage, Spec §Clarifications]
- [x] CHK012 Are recovery requirements defined for a reply saved before the final record write? [Recovery, Spec §Edge Cases]
- [x] CHK013 Is the case "no quiet folder configured" specified? [Coverage, Spec §US5/AC2]

## Non-Functional and Dependencies

- [x] CHK014 Is the zero-real-call, zero-connection rule stated for every drill? [Non-Functional, Spec §FR-009]
- [x] CHK015 Is the job-object start window recorded as a known limitation with a drill? [Assumption, Spec §Assumptions, §US6]
- Reviewed 2026-12-17: all 15 items met; CHK009 needed FR-003 to state that plan inputs are refused as factory.mixed and only the binary hash is checked by consent.
