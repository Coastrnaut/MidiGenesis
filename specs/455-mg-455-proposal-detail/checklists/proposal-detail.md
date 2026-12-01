# Proposal Detail Requirements Quality Checklist: MG-455

**Purpose**: Reviewer audit of the MG-455 requirements (no reasoning claims, real provenance, changes and region, measures, privacy, accessibility, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the implementation is done. Generated items are left unchecked.

## Requirement Completeness

- [x] CHK001 - Are all provenance fields enumerated and tied to stored records? [Completeness, Spec §FR-001]
- [x] CHK002 - Are all change kinds (added, removed, modified) and their shown values specified? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the "exact changed region" defined (old and new positions, bars, tracks, footprint)? [Completeness, Spec §Clarifications]
- [x] CHK004 - Are the source labels for mock, native and provider results defined? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [x] CHK005 - Are the rationale heading and disclaimer wording fixed, including the "no summary" text? [Clarity, Spec §FR-006]
- [x] CHK006 - Is the list of forbidden reasoning claims explicit enough to be checked? [Clarity, Spec §FR-007, §SC-002]
- [x] CHK007 - Is "linked audit row" defined by which stored hashes? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK008 - Is the rationale source consistent with section 6 (structured output, no private reasoning) and the transcript rules (opt-in, separate)? [Consistency]
- [x] CHK009 - Are measure labels consistent with the inbox comparison (estimates, unknown stays unknown)? [Consistency, Spec §FR-004]

## Acceptance Criteria Quality

- [x] CHK010 - Can SC-001 be checked field by field against stored records? [Measurability, Spec §SC-001]
- [x] CHK011 - Is "viewing stores nothing" measurable (record counts)? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are unknown candidates, unchanged proposals and stale bases covered? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Is recording a second, different summary for the same candidate addressed? [Edge Case, Spec §FR-006]
- [x] CHK014 - Is read-only behaviour specified for viewing and recording? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK015 - Is "no provider contact, no transcript read" stated? [Security, Spec §NFR-001]
- [x] CHK016 - Are privacy limits on rationale records stated? [Privacy, Spec §NFR-002]
- [x] CHK017 - Are keyboard access, spoken names and table headings required? [Accessibility, Spec §FR-009]

## Dependencies, Assumptions and Evidence

- [x] CHK018 - Is the seam with the ingestion path (who records rationales, who links audit rows) documented? [Dependency, plan.md divergence note]
- [x] CHK019 - Are candidate store and audit regressions named as unaffected? [Regression, Gap]

## Notes

- Agent review pass 2026-12-01: CHK019 gap resolved with a regression assumption in the spec. Items left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; offline panels and core checks only; shell docking and provider rationale recording are follow-ups noted in the merge
