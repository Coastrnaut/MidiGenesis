# Stress Fixture Requirements Checklist: MG-543 Stress fixtures

**Purpose**: Unit tests for the requirements of the named stress cases (counts, bounds, originality, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned; `[x]` means the reviewer judged the requirement-quality criterion satisfied. Generated
unchecked for the lead (autonomous run; depth standard; audience PR reviewer).

## Requirement Completeness

- [ ] CHK001 Are all three cases named with seed, note count, bars and tracks? [Completeness, Spec §FR-001]
- [ ] CHK002 Are the expected per-track counts defined by a formula a reviewer can recompute? [Completeness, Spec §FR-001, Data model]
- [ ] CHK003 Is the fingerprint's content (what is included, what is excluded) specified? [Completeness, Clarifications]
- [ ] CHK004 Is the persistence decision (generated on demand, not stored) stated together with the optional file export? [Completeness, Clarifications, Spec §FR-006]

## Requirement Clarity

- [ ] CHK005 Is "bounded creation" quantified (note cap, bar cap, exact reservation, time bound and the build type it applies to)? [Clarity, Clarifications, Spec §SC-003]
- [ ] CHK006 Is "no copyrighted music" turned into checkable statements (no external data read; seed-only content)? [Clarity, Spec §FR-007]

## Requirement Consistency

- [ ] CHK007 Is the song160 size consistent with the MG-431 gate and MG-542 baseline it claims to match? [Consistency, Clarifications]
- [ ] CHK008 Does FR-008 (existing content unchanged) agree with keeping the MG-430 generator rather than replacing it? [Consistency, Research]

## Acceptance Criteria Quality

- [ ] CHK009 Can SC-001..SC-004 be verified by an automated check without human judgement? [Measurability, Spec §SC]
- [ ] CHK010 Is the 10 s creation bound tied to a named host and build type rather than stated universally? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK011 Are refusals defined for zero notes/bars, fewer notes than tracks, above-cap notes/bars and unknown names? [Edge Case, Spec §FR-004, §US1]
- [ ] CHK012 Is overwriting an existing file covered (refused without an explicit flag)? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 Is the MIDI import event limit compared with the largest case? [Edge Case, Spec §Edge Cases]

## Non-Functional: network, privacy, durability, control

- [ ] CHK014 Is it stated that the fixtures need no network and no Qt (core only)? [Non-functional, Plan]
- [ ] CHK015 Are lock/revision invariants, keyboard access and human control explicitly out of scope because the feature creates test data only? [Scope, Gap]
- [ ] CHK016 Is it required that written files go only to a path the user chooses? [Data ownership, Spec §FR-006]

## Dependencies and Assumptions

- [ ] CHK017 Is the dependency on the MG-430 track roles/proportions documented? [Assumption, Spec §Assumptions]
- [ ] CHK018 Are measured creation numbers required to carry host and load information? [Evidence, Plan Constitution VI]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
