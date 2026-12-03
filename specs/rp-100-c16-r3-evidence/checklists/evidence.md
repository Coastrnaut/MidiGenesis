# Evidence Requirements Quality Checklist: Evidence C16-R3 (RP-100)

**Purpose**: Unit tests for the requirements of the C16-R3 evidence task (verification, duplicate scout merge, contrary
fields, argument note, write scope)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement well written, not that the work is done.
Defaults (autonomous): depth standard, audience integration lead / independent re-reviewer. `/speckit-implement`
reads checklist state but does not modify markers.

## Requirement Completeness
- [x] CHK001 - Are all three verification checks required for each of the three works before merging? [Completeness, Spec §FR-002] (Met: FR-002, US1 scenarios 1-2)
- [x] CHK002 - Is the role of each work (link vs contrary) specified? [Completeness, Spec §Context, research.md R3] (Met: Context lists Nelias as link, Datseris and Senn as contrary; FR-003)
- [x] CHK003 - Is the requirement to fill empty `entailment`/`limitations` of contrary items from the text read specified? [Completeness, Spec §FR-006] (Met: FR-006)
- [x] CHK004 - Are the argument note's required contents, including the quantized-timing concession, specified? [Completeness, Spec §US2] (Met: US2 scenario 1 and FR-007)

## Requirement Clarity
- [x] CHK005 - Is the duplicate-scout rule (merge once, one `merged_from`, note naming the other scout) unambiguous? [Clarity, Spec §FR-013] (Met: FR-013 and Clarifications Senn Q)
- [x] CHK006 - Is the separation of "encodes variation" (claimed) from "improves quality" (not claimed) stated precisely? [Clarity, Spec §US2] (Met: US2 Independent Test and Clarifications Nelias quality Q)
- [x] CHK007 - Is the directness rule for Nelias (symbolic transcriptions vs listening on recordings) stated clearly enough to apply? [Clarity, Spec §Clarifications] (Met: Clarifications Nelias directness Q)
- [x] CHK008 - Is the "awaiting re-review" status expressed so the integration step can detect merged items? [Clarity, Spec §FR-010] (Met: FR-003 revision: 3 + merged_from; FR-010)

## Requirement Consistency
- [x] CHK009 - Is FR-003's `merged_from` wording consistent with FR-013 and the data model for Senn? [Consistency, Spec §FR-003, §FR-013] (Met: FR-003 names one scout source, FR-013 picks one value for duplicates; Clarifications fix scout-contra for Senn)
- [x] CHK010 - Is the PDF cache location (`docs/pdf/`) consistent with the umbrella and ledger wording, or is the difference explained? [Consistency, Spec §Clarifications] (Met: Clarifications: docs/pdf/ primary, out/paper-cache legacy)
- [x] CHK011 - Is the handling of Nelias under both C16-R3 and C16-R4 consistent across both specs? [Consistency, Spec §Edge Cases] (Met: Edge Cases bullet 3 here matches rp-101 Edge Cases and FR-012)

## Acceptance Criteria Quality
- [x] CHK012 - Is SC-001's count ("3 of 3 distinct works") consistent with four candidate records? [Measurability, Spec §SC-001] (Met: SC-001 now explains 4 records -> 3 works)
- [x] CHK013 - Can SC-003 (named works are counted or merged) be judged objectively? [Measurability, Spec §SC-003] (Met: SC-003 checkable against links/contrary lists)

## Scenario and Edge Case Coverage
- [x] CHK014 - Are requirements defined for number mismatches (456 solos, 160 listeners, 79/81) between findings and text? [Edge Case, Spec §Edge Cases] (Met: Edge Cases bullet 2)
- [x] CHK015 - Are requirements defined for a hash mismatch between the two Senn cache files? [Edge Case, Gap] (Met: new Edge Case for the two Senn cache files)
- [x] CHK016 - Is the concurrent-edit risk on `lit/C16.json` addressed? [Coverage, Spec §Edge Cases] (Met: Edge Cases last bullet)

## Dependencies and Assumptions
- [x] CHK017 - Is the assumption that no new search is needed justified? [Assumption, Spec §Assumptions] (Met: Assumptions now justify (3/2 met; scout round 3 supplied candidates))
- [x] CHK018 - Is it stated that listening results concern the cited stimuli and listeners only (no MidiGenesis claim)? [Assumption, Spec §US2] (Met: new FR-015)

## Notes
- Items are left unchecked for the independent reviewer.
