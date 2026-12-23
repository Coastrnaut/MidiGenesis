# Sending Checklist: MG-4314 A text for an AI is never cut silently

**Purpose**: Are the requirements about privacy, cost and honest messages complete, clear and testable?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: The boxes belong to a reviewer who did not write the spec. `[x]` means that the requirement is written well enough.
It does not mean that the code is done.

## Requirement Completeness

- [ ] CHK001 Is there one complete list of the routes to an AI, and does the spec point to it? [Completeness, Spec §FR-001]
- [ ] CHK002 Does the list give, for each route, the limit today, what the person sees and what goes out? [Completeness, research §2]
- [ ] CHK003 Is it defined what counts as "booked", so that every kind of booking is covered? [Completeness, Spec §Words, §FR-003]
- [ ] CHK004 Are budgets outside the provider's own layers named one by one? [Completeness, Spec §FR-009]
- [ ] CHK005 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-017]
- [ ] CHK006 Are all texts in the program that speak of a cut named: provider window, payload view, privacy summary? [Completeness, Spec §FR-012, §FR-013]

## Requirement Clarity

- [ ] CHK007 Is the limit a number with a unit, and is it clear which text it applies to? [Clarity, Spec §FR-004, §FR-005]
- [ ] CHK008 Is it clear whether the size is counted before or after private data is replaced? [Clarity, Spec §Words]
- [ ] CHK009 Is it clear what happens at exactly the limit and one byte above it? [Clarity, Spec §FR-005]
- [ ] CHK010 Is the content of the refusal's message defined so that two people would write the same facts? [Clarity, Spec §FR-002]
- [ ] CHK011 Is the message free of any part of the person's text? [Clarity, contracts/refusal.md]

## Requirement Consistency

- [ ] CHK012 Do the routes with a limit of their own have the same numbers in the spec, the research and the contract? [Consistency, Spec §FR-004, §FR-016]
- [ ] CHK013 Is the rule "whole or refused" consistent with the tool loop's own limit for tool answers? [Consistency, Spec §FR-001, §FR-010]
- [ ] CHK014 Do the requirements keep the wording that is sent, the factory's bytes, the payload hash, the consent wording and the usage guard unchanged? [Consistency, Spec §FR-007, §FR-015]

## Acceptance Criteria Quality

- [ ] CHK015 Can each success criterion be judged by counting requests, bookings or bytes? [Measurability, Spec §SC-001 to §SC-004]
- [ ] CHK016 Does a criterion exist that fails when the old limit is put back? [Measurability, Spec §SC-003]

## Scenario Coverage

- [ ] CHK017 Are requirements written for the later requests of one action: tool turns, repair turns, several alternatives? [Coverage, Spec §Story 3, §Edge Cases]
- [ ] CHK018 Is it defined what stays booked when the first request went out and the second is refused? [Coverage, Spec §Story 3]
- [ ] CHK019 Is it defined where the person reads the reason on each route that a person can start? [Coverage, Spec §FR-011]
- [ ] CHK020 Is the order of the refusal and the question for consent defined? [Coverage, Spec §FR-008]

## Edge Case Coverage

- [ ] CHK021 Is a limit in the middle of a letter covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK022 Is a text that cannot be checked for private data covered? [Edge Case, Spec §FR-006]
- [ ] CHK023 Are many messages, each under the limit, covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK024 Is a wrong link in the audit after a refusal covered? [Edge Case, Spec §FR-014]

## Dependencies & Assumptions

- [ ] CHK025 Is the higher cost of a longer text named, with the reason why no new question is needed? [Assumption, Spec §Assumptions]
- [ ] CHK026 Is it said which cuts stay because they announce themselves, and why? [Assumption, Spec §Assumptions, research §5]
- [ ] CHK027 Is the dependency on the next batch named, with the sentences that must change after it? [Dependency, Spec §Assumptions, plan]
- [ ] CHK028 Is the case of a local server with an unknown context length named as a known limit? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads the state of the boxes and does not change it.
