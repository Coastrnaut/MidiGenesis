# Agent Findings Requirements Quality Checklist: MG-472

**Purpose**: Reviewer audit of the MG-472 requirements (durable sources, severity honesty, navigation to note/section, metric caveats, regression, locks/revisions, network, durability, privacy, keyboard access, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the implementation is done. Generated items are left unchecked; `/speckit-implement` reads them but never changes the markers.

## Requirement Completeness

- [ ] CHK001 - Are all durable sources of findings enumerated, and is it stated that unstored findings are not shown? [Completeness, Spec §Clarifications, §FR-002]
- [ ] CHK002 - Are all fields of a recorded critic finding listed? [Completeness, Spec §FR-001]
- [ ] CHK003 - Are the parts of a navigation target (track, bars, ticks, sections, present and missing notes) specified? [Completeness, Spec §FR-004]
- [ ] CHK004 - Are the caveat elements for metric findings and the label for stated findings specified? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK005 - Are the severity level cut-offs and the "severity not recorded" wording fixed? [Clarity, Spec §FR-003]
- [ ] CHK006 - Is the sort order defined with tie-breakers? [Clarity, Spec §FR-007]
- [ ] CHK007 - Is it clear which song version targets are resolved against (head of the session's branch)? [Clarity, Spec §FR-004, §Assumptions]

## Requirement Consistency

- [ ] CHK008 - Is the stated-finding label consistent with MG-455 ("the result's own statement, not the model's reasoning")? [Consistency, Spec §FR-006]
- [ ] CHK009 - Are severity semantics consistent with MG-216 (severity = flag confidence 0..1)? [Consistency, Spec §FR-001, §FR-003]

## Acceptance Criteria Quality

- [ ] CHK010 - Can "navigate directly to note/section" be verified objectively (target equality, keyboard and pointer activation)? [Measurability, Spec §SC-002]
- [ ] CHK011 - Are the forbidden claims (listening, reasoning, quality) listed concretely enough to check? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are missing notes, bars outside the song and unregistered metrics covered? [Coverage, Spec §Edge Cases]
- [ ] CHK013 - Are damaged records, empty views, empty reports and duplicates covered? [Coverage, Spec §Edge Cases, §FR-008]
- [ ] CHK014 - Is the read-only workspace behaviour defined for viewing and recording? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK015 - Is "no network, no Qt in core, viewing stores nothing" stated as a requirement? [Spec §NFR-001]
- [ ] CHK016 - Are privacy limits (no transcripts, raw responses, credentials, paths) stated? [Spec §NFR-002]
- [ ] CHK017 - Is the performance target quantified with size and host? [Clarity, Spec §NFR-003]
- [ ] CHK018 - Are keyboard access, spoken names and non-colour severity cues required? [Coverage, Spec §FR-003, §FR-009]

## Dependencies, Invariants and Evidence

- [ ] CHK019 - Is it stated that the view never changes music, locks or revisions, and that recording adds only an append-only record? [Gap resolved, Spec §Dependency, §FR-001]
- [ ] CHK020 - Are prior regressions identified (MG-216 critic, MG-374 critique loop, MG-455 rationale)? [Dependency, Plan §Testing]
- [ ] CHK021 - Is the parallel MG-467..471 seam documented as a divergence note? [Dependency, Plan §Divergence note]
- [ ] CHK022 - Is the evidence expected (red phase, Release and core-only targeted runs, mock/native labelling) identified? [Traceability, Plan §Testing]

## Notes

- 22 items, all unchecked for the lead's review.
