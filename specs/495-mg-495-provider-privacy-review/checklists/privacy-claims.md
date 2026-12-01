# Privacy Claims Checklist: MG-495 Provider privacy review

**Purpose**: Reviewer-owned "unit tests for English" on the MG-495 requirements
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that implementation is
complete. Generated unchecked; `/speckit-implement` never toggles these markers.

## Requirement Completeness

- [x] CHK001 - Is a recipient requirement defined for every provider kind, including the offline case? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK002 - Are "what is sent" and "what is never sent" both required per provider? [Completeness, Spec §FR-002]
- [x] CHK003 - Is an explicit "unknown" disclosure required wherever MidiGenesis cannot know retention? [Completeness, Spec §FR-002]
- [x] CHK004 - Are code/in-app discrepancies required to be listed as follow-ups with owners? [Completeness, Spec §FR-005, §US3]

## Requirement Clarity

- [x] CHK005 - Is "blanket claim" defined by an explicit phrase list and an exact exception rule? [Clarity, Spec §Clarifications, §FR-003]
- [x] CHK006 - Is "attributed provider statement" defined (source ID plus attribution on the same line)? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is the check date stated and is re-verification ownership named? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK008 - Is the handling of conflicting provider statements (S414 vs S415) consistent between spec and plan research? [Consistency, Spec §Edge Cases]
- [x] CHK009 - Is the divergence (no code change) consistent with the follow-up requirement? [Consistency, Spec §Divergence note, §FR-005]

## Acceptance Criteria Quality

- [x] CHK010 - Are the self-test's defect kinds quantified? [Measurability, Spec §SC-003]
- [x] CHK011 - Is SC-002 objectively verifiable for both the new docs and the audited guides? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are Covered Model, LAN profile, unknown local server identity and page-change cases addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Is the case of a local endpoint forwarding data externally (proxy, MCP) addressed? [Coverage, Spec §US1/AC2]
- [x] CHK014 - Is the API key's transmission to the provider (header, not body) addressed without implying the key stays local? [Gap]

## Non-Functional Requirements

- [x] CHK015 - Is offline-only verification (no provider requests) required for the research and checker? [Security, Spec §Assumptions]
- [x] CHK016 - Are key text, e-mail addresses and user-profile paths excluded from the docs? [Privacy, Gap]

## Dependencies and Assumptions

- [x] CHK017 - Is the dependency on the MG-179 in-app disclosure documented as unchanged? [Dependency, Spec §Assumptions]
- [x] CHK018 - Are sources S414..S419 required with full register fields? [Traceability, Spec §FR-008]

## Notes

- 18 items, all unchecked for the lead's review.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; evidence-class rules and attributed provider statements cross-checked against the checker self-tests.
