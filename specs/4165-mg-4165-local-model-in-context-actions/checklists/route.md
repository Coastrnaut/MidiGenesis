# Route Checklist: Vary, Regenerate and Revise can use a connected local model

**Purpose**: Review the quality of the requirements for the route the context AI actions use (MG-4165)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/context-route.md](../contracts/context-route.md)

**Note**: `[x]` means the reviewer judged the requirement text to meet the criterion; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are all three actions (Vary, Regenerate, Revise) named as covered by the local route? [Completeness, Spec §FR-001] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at b20a0a4584))
- [x] CHK002 - Is what a stored candidate must name (the local model's provider profile) specified? [Completeness, Spec §FR-002] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at b20a0a4584))
- [x] CHK003 - Are the situations in which no route can be used listed (none connected, no model, network mode; an unreachable server is found when the request fails)? [Completeness, Spec §FR-005] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at b20a0a4584): its words repaired as the reader wrote ("server unreachable" taken out))
- [x] CHK004 - Is it stated that the ledger's named cause was checked and found not literal, and how the real cause is found? [Completeness, Spec §Checked in the code, Plan §Summary] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at b20a0a4584))

## Requirement Clarity

- [x] CHK005 - Is "the route" defined as the person's chosen provider only? [Clarity, Spec §FR-004a, Clarifications] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at b20a0a4584))
- [x] CHK006 - Is where the reason appears (route choice and status line of the action window) stated? [Clarity, Spec §FR-005, Clarifications] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at b20a0a4584))
- [x] CHK007 - Is "announced as offline" tied to the person choosing the offline engine, not a switch by itself? [Clarity, Spec §FR-004] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at b20a0a4584))

## Requirement Consistency

- [x] CHK008 - Is the no-switch rule consistent with MG-4048's stop at the first failed answer? [Consistency, Spec §FR-003, Contract §4] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at b20a0a4584))
- [x] CHK009 - Do the spec, plan and contract use the same route wording ("Connected model ...")? [Consistency, Contract §2-3, Research R3] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at b20a0a4584))
- [x] CHK010 - Is "Claude and the API route unchanged" consistent with the plan's limits on the fix? [Consistency, Spec §FR-007, Plan §Summary] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at b20a0a4584))

## Acceptance Criteria Quality

- [x] CHK011 - Are SC-001..SC-005 countable from the window test (candidates, requests per stand-in, sentences, addresses)? [Measurability, Spec §SC] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at b20a0a4584))
- [x] CHK012 - Is the planted fault named and tied to the tests it must fail? [Acceptance, Spec §FR-008, Quickstart] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at b20a0a4584))

## Scenario and Edge Case Coverage

- [x] CHK013 - Is a failed local answer covered (shown, nothing resent, no other route)? [Coverage, Spec §US2] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at b20a0a4584))
- [x] CHK014 - Is switching provider while the window is open covered? [Edge Case, Spec §Edge Cases] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at b20a0a4584))
- [x] CHK015 - Is a local model on another computer covered (consent and network rules, refused in local-only mode)? [Edge Case, Spec §Edge Cases] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at b20a0a4584))
- [x] CHK016 - Are locks and a stale reviewed version covered as unchanged refusals? [Coverage, Spec §Edge Cases] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at b20a0a4584))

## Non-Functional, Dependencies and Assumptions

- [x] CHK017 - Is "nothing leaves the machine" in local-only mode stated measurably (every request to the loopback address)? [Non-functional, Spec §SC-004] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at b20a0a4584))
- [x] CHK018 - Are the tests described as the person's way through the window offscreen with a loopback stand-in and no network? [Non-functional, Spec §FR-008] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at b20a0a4584))
- [x] CHK019 - Are the dependency (MG-4048) and "new songs only, no stored change" stated? [Dependency, Spec §Input, §Assumptions] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at b20a0a4584))
- [x] CHK020 - Is the decision rule after the probe stated (fix only the named cause, always show the reason)? [Assumption, Research R2] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-dd-other-song.md (reader DD at b20a0a4584))
- [x] CHK021 Which public page names this behaviour, and does it change with this feature? (open; the reader's answer: docs/guides/quickstart.md, step 4, changes) -> right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 20 (reader EE at 4af90482cd): docs/guides/quickstart.md step 4, both places, changes

## Notes

- Reviewer-owned. `/speckit-implement` reads this checklist and does not change its markers.
