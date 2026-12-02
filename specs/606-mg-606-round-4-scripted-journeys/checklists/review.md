# Review Checklist: MG-606 Round 4 scripted journeys

**Purpose**: Unit tests for the MG-606 requirements (scripted labelling, measurement, regression, invariants, network,
durability, human control, privacy, keyboard, evidence)
**Created**: 2026-12-02
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement quality satisfied, not that code is done.
`/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [x] CHK001 - Are all seven plan-listed journey areas plus the MG-611 tool-loop path named as journeys? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the content of each journey's oracles (connection state, mock counters, committed song) specified? [Completeness, Spec §FR-002, Plan §Journeys]
- [x] CHK003 - Are the required acceptance conditions listed per journey with their expected status? [Completeness, Spec §FR-005, Contract]
- [x] CHK004 - Is the rendered summary's content (measured items, counts, error rates, limitations, disclaimer) defined? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 - Is "error rate" defined precisely (step error rate and completion rate, refusals counted separately)? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is "scripted, not human usability" stated as an exact label the record must carry? [Clarity, Spec §FR-004]
- [x] CHK007 - Is it clear which provider path each AI journey measures (local mock vs tool-capable Claude mock)? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK008 - Is the reuse of the MG-552 report schema consistent with the plan's claim of no schema change? [Consistency, Spec §Assumptions, Plan §Summary]
- [x] CHK009 - Is the decision not to re-record the MG-314 baseline consistent with FR-008 and justified in writing? [Consistency, Spec §FR-008]

## Acceptance Criteria Quality

- [x] CHK010 - Are SC-001..SC-004 objectively measurable from the committed record alone? [Measurability, Spec §SC]
- [x] CHK011 - Is the start-screen target (at most 3 primary actions) traceable to the plan target MG-586? [Traceability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are failure scenarios (failing model list, unreachable control) covered by requirements, including gaps with owners? [Coverage, Spec §Edge Cases]
- [x] CHK013 - Is the behaviour for a dialog returning to the front defined so it is neither an error nor a new dialog? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Are requirements defined for unstable counts between runs and for concurrent benchmark processes? [Edge Case, Spec §Edge Cases]

## Invariants, Network, Durability, Human Control

- [x] CHK015 - Do requirements state that song, revision and transport are unchanged by tab and page switches? [Coverage, Spec §US4]
- [x] CHK016 - Is "main unchanged until the person approves" required for both AI journeys, with a committed version after approval? [Coverage, Spec §US3]
- [x] CHK017 - Is "zero real provider or non-loopback contact" a stated requirement and success criterion, including the owner's LM Studio port exclusion? [Coverage, Spec §FR-003, SC-004]
- [x] CHK018 - Are "nothing contacted before acceptance" and "never resent after a failure" required outcomes? [Coverage, Spec §US1, US2]

## Privacy, Keyboard, Evidence

- [x] CHK019 - Is it required that the fake key appears only in the run's credential store and never in settings or the record? [Privacy, Spec §US2]
- [x] CHK020 - Are keyboard paths (Ctrl+Tab, Ctrl+4, Ctrl+5) specified as the measured inputs for navigation journeys? [Coverage, Spec §US4]
- [x] CHK021 - Is the evidence set (record location, run count, build configuration, CTest names) specified? [Completeness, Spec §FR-005, Plan §Structure]
- [x] CHK022 - Are mock labels required wherever a mock answer could be mistaken for a real model result? [Clarity, Spec §FR-003]

## Notes

- Generated 2026-12-02 for the lead review; all items left unchecked.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; Lead review 2026-12-02: requirement present in spec.md and traced in tasks.md/tests
