# Task Success Harness Requirements Checklist: MG-552 Task success harness

**Purpose**: Unit tests for the requirements of the scripted journey harness (measurement, labelling, invariants)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned; `[x]` means the reviewer judged the requirement-quality criterion satisfied. Generated
unchecked for the lead (autonomous run; depth standard; audience PR reviewer). `/speckit-implement` reads checklist
state but does not modify markers.

## Requirement Completeness

- [x] CHK001 Are all six base journeys named with a goal, precondition and oracle? [Completeness, Spec §FR-003, Plan §Base journeys]
- [x] CHK002 Are the counted interaction kinds (clicks, key chords, keystrokes, typed characters, dialogs, primary actions) all defined? [Completeness, Clarifications]
- [x] CHK003 Are the step outcomes and run outcomes defined with the rules that derive one from the other? [Completeness, Spec §FR-004, §FR-005]
- [x] CHK004 Is the content of the host record (processor, logical CPUs, load sample, build configuration, revision) specified? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK005 Are completion rate and step error rate defined by formulas with numerator and denominator? [Clarity, Clarifications]
- [x] CHK006 Is the timed interval (start and end) defined, including which preconditions are untimed? [Clarity, Clarifications]
- [x] CHK007 Is "scripted, not a usability result" defined as fixed label text the checker can test? [Clarity, Spec §FR-009]
- [x] CHK008 Is a gap defined with the fields it must carry (missing control, owning feature)? [Clarity, Spec §US4]

## Requirement Consistency

- [x] CHK009 Are the interaction conventions consistent with the MG-303/MG-314 counting rules? [Consistency, Clarifications]
- [x] CHK010 Is the exclusion of gap steps from both rates consistent across spec, data model and checker contract? [Consistency, Data model, Contract]
- [x] CHK011 Do the oracles read committed workspace state consistently with the Studio 2.0 durability rules (acknowledged only after commit)? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [x] CHK012 Can SC-001..SC-005 be decided from the recorded report and checker output alone? [Measurability, Spec §SC]
- [x] CHK013 Is the stability requirement for interaction counts across runs objectively testable? [Measurability, Spec §FR-008]

## Scenario Coverage

- [x] CHK014 Are expected-refusal probes (error states that must change nothing) required for at least one journey? [Coverage, Plan §restore]
- [x] CHK015 Are recovery scenarios (close and reopen of the workspace) covered by a journey? [Coverage, Spec §US1 scenario 6]
- [x] CHK016 Are lock and revision invariants (no change outside the active track, one version per gesture) stated in an oracle? [Coverage, Plan §edit]

## Edge Case Coverage

- [x] CHK017 Are unexpected dialogs, hidden controls, asynchronous timeouts and visible-platform starts addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK018 Is behaviour defined when another checkout's benchmark is running (refusal versus counts-only)? [Edge Case, Spec §FR-011]

## Non-Functional Requirements

- [x] CHK019 Is the no-network requirement stated as a run failure condition with no provider configured? [Security, Spec §FR-001, §SC-004]
- [x] CHK020 Are privacy requirements for reports (no user-profile paths, no e-mail addresses, no credentials) specified? [Privacy, Contract §8]
- [x] CHK021 Is keyboard access of the journeys represented (shortcut steps counted separately from pointer steps)? [Accessibility, Plan §Base journeys]
- [x] CHK022 Is the timeout of a run specified with its exit behaviour? [Reliability, Plan §Design]

## Dependencies & Assumptions

- [x] CHK023 Is the dependence on panels not yet in the shell (MG-466, MG-481, MG-511) recorded as gaps rather than assumed present? [Dependency, Spec §Assumptions]
- [x] CHK024 Is the precondition plan for the compare journey documented as untimed setup with its rationale? [Assumption, Clarifications]
- [x] CHK025 Are evidence requirements (raw log, report, checker output, source revision) stated? [Traceability, Plan §Project Structure]

## Notes

- 25 items, all unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; scripted journeys and recorded-evidence tooling; owner-pending items listed as pending; release on hold
