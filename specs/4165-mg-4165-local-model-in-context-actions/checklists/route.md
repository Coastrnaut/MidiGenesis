# Route Checklist: Vary, Regenerate and Revise can use a connected local model

**Purpose**: Review the quality of the requirements for the route the context AI actions use (MG-4165)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/context-route.md](../contracts/context-route.md)

**Note**: `[x]` means the reviewer judged the requirement text to meet the criterion; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are all three actions (Vary, Regenerate, Revise) named as covered by the local route? [Completeness, Spec §FR-001]
- [x] CHK002 - Is what a stored candidate must name (the local model's provider profile) specified? [Completeness, Spec §FR-002]
- [x] CHK003 - Are the situations in which no route can be used listed (none connected, no model, server unreachable, network mode)? [Completeness, Spec §FR-005]
- [x] CHK004 - Is it stated that the ledger's named cause was checked and found not literal, and how the real cause is found? [Completeness, Spec §Checked in the code, Plan §Summary]

## Requirement Clarity

- [x] CHK005 - Is "the route" defined as the person's chosen provider only? [Clarity, Spec §FR-004a, Clarifications]
- [x] CHK006 - Is where the reason appears (route choice and status line of the action window) stated? [Clarity, Spec §FR-005, Clarifications]
- [x] CHK007 - Is "announced as offline" tied to the person choosing the offline engine, not a switch by itself? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK008 - Is the no-switch rule consistent with MG-4048's stop at the first failed answer? [Consistency, Spec §FR-003, Contract §4]
- [x] CHK009 - Do the spec, plan and contract use the same route wording ("Connected model ...")? [Consistency, Contract §2-3, Research R3]
- [x] CHK010 - Is "Claude and the API route unchanged" consistent with the plan's limits on the fix? [Consistency, Spec §FR-007, Plan §Summary]

## Acceptance Criteria Quality

- [x] CHK011 - Are SC-001..SC-005 countable from the window test (candidates, requests per stand-in, sentences, addresses)? [Measurability, Spec §SC]
- [x] CHK012 - Is the planted fault named and tied to the tests it must fail? [Acceptance, Spec §FR-008, Quickstart]

## Scenario and Edge Case Coverage

- [x] CHK013 - Is a failed local answer covered (shown, nothing resent, no other route)? [Coverage, Spec §US2]
- [x] CHK014 - Is switching provider while the window is open covered? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is a local model on another computer covered (consent and network rules, refused in local-only mode)? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Are locks and a stale reviewed version covered as unchanged refusals? [Coverage, Spec §Edge Cases]

## Non-Functional, Dependencies and Assumptions

- [x] CHK017 - Is "nothing leaves the machine" in local-only mode stated measurably (every request to the loopback address)? [Non-functional, Spec §SC-004]
- [x] CHK018 - Are the tests described as the person's way through the window offscreen with a loopback stand-in and no network? [Non-functional, Spec §FR-008]
- [x] CHK019 - Are the dependency (MG-4048) and "new songs only, no stored change" stated? [Dependency, Spec §Input, §Assumptions]
- [x] CHK020 - Is the decision rule after the probe stated (fix only the named cause, always show the reason)? [Assumption, Research R2]

## Notes

- Reviewer-owned. `/speckit-implement` reads this checklist and does not change its markers.
