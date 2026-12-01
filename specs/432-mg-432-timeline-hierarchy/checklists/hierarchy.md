# Timeline Hierarchy Requirements Checklist: MG-432 Timeline hierarchy

**Purpose**: Reviewer-owned unit tests for the requirements of the derived section/track/clip timeline read model.
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/hierarchy-contract.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; not implementation completion. Generated unchecked for the lead. `/speckit-implement` reads checklist state but does not modify markers.

Defaults (autonomous run): depth Standard; audience lead reviewer at merge; focus single authority and derivation exactness.

## Requirement Completeness

- [ ] CHK001 Are all three hierarchy levels (section row, track lanes, clips) and their fields enumerated? [Completeness, Spec §FR-001, §FR-004, §FR-005]
- [ ] CHK002 Is the rule assigning each note to exactly one clip stated, including notes outside all sections? [Completeness, Spec §FR-003]
- [ ] CHK003 Are all typed refusals and the skipped-note rule listed with their triggers? [Completeness, Spec §FR-009, Clarifications]
- [ ] CHK004 Is the plan status set (none, matched, detached, unloadable) and its comparison rule fully defined? [Completeness, Spec §FR-008, data-model]

## Requirement Clarity

- [ ] CHK005 Is "derived from the canonical score and plan" made concrete (which song fields and which plan fields are read)? [Clarity, Spec §FR-001, §FR-008]
- [ ] CHK006 Is "no duplicated editable timeline authority" expressed as checkable properties (read-only type, byte-identical song, staleness, no persistence)? [Clarity, Spec §FR-006, §FR-007, Clarifications]
- [ ] CHK007 Are section boundaries defined in exact ticks from the meter map rather than in seconds or pixels? [Clarity, Spec §FR-002]
- [ ] CHK008 Is the section key format and its versioning stated, given that sections have no stored ID? [Clarity, Assumptions]

## Requirement Consistency

- [ ] CHK009 Is the overlapping-section rule consistent between the edge cases, clarifications and data model (earliest-starting section owns overlap)? [Consistency, Spec §Edge Cases, Clarifications]
- [ ] CHK010 Are the note-validity rules consistent with the MG-407 piano-roll scene so both views count the same notes? [Consistency, Clarifications]
- [ ] CHK011 Is the score stated as authoritative in every plan-status case, with no requirement implying recompilation? [Consistency, Spec §US3, §FR-008]

## Acceptance Criteria Quality

- [ ] CHK012 Is the oracle for SC-001 independent of the implementation (brute-force derivation)? [Measurability, Spec §SC-001]
- [ ] CHK013 Is the large-fixture outcome stated as measured-and-recorded rather than an unverified performance claim? [Measurability, Spec §SC-005]
- [ ] CHK014 Is staleness after edits tied to a concrete set of edit kinds? [Measurability, Spec §SC-004, plan]

## Scenario and Edge Case Coverage

- [ ] CHK015 Are empty song, empty track, no sections, gaps and overlaps all addressed? [Coverage, Spec §Edge Cases]
- [ ] CHK016 Is the behaviour after a failed build (keep previous model marked stale) specified for the UI consumer? [Coverage, Exception Flow, Clarifications]
- [ ] CHK017 Are invalid section ranges (zero/negative bars, negative start, beyond tick range) covered? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK018 Are "no Qt, no network, no I/O" and the core-only build stated as requirements? [Non-Functional, Spec §FR-010]
- [ ] CHK019 Is it explicit that the model stores no user text beyond what the song already holds and is never persisted (privacy, durability unaffected)? [Non-Functional, Spec §FR-006]
- [ ] CHK020 Is keyboard and screen-reader access explicitly assigned to the later interactive features rather than silently omitted? [Coverage, Assumptions]
- [ ] CHK021 Are lock and revision invariants addressed (locks displayed via counts only; no edit path; fingerprint as revision proxy until the workspace revision exists)? [Consistency, Spec §FR-004, research Decision 5]

## Dependencies and Assumptions

- [ ] CHK022 Is the divergence (built ahead of MG-411..MG-431) and the dependency on MG-407..MG-410 contracts recorded? [Dependency, Spec header]
- [ ] CHK023 Is prior-functionality preservation stated (existing studio timeline widget and editors unchanged)? [Assumption, Gap]
