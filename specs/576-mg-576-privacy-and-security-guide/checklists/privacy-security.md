# Privacy and Security Requirements Checklist: MG-576

**Purpose**: Unit tests for the requirements of the privacy and security guide and threat-model alignment
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement quality satisfied, not that the work is
done. `/speckit-implement` reads this state but never changes the markers.

## Requirement Completeness

- [x] CHK001 - Are all pipeline layers of the provider data flow required, in the factory's order? [Completeness, Spec §FR-001]
- [x] CHK002 - Are both transcript mechanisms (workspace vault and older per-session files) required to be described separately? [Completeness, Spec §FR-002]
- [x] CHK003 - Are archive, backup and export exclusions each required, including the protected-archive option? [Completeness, Spec §FR-003]
- [x] CHK004 - Are credential sources, precedence, masking, redaction and "no credentials in projects" all required? [Completeness, Spec §FR-004]
- [x] CHK005 - Is the set of Round 3 threats to add to the register enumerated? [Completeness, Spec §FR-007, Clarifications]
- [x] CHK006 - Are the error codes the guide must explain listed exactly? [Completeness, Spec §Error states]

## Requirement Clarity

- [x] CHK007 - Is "no blanket retention promises" made objective by an explicit phrase list and allowed qualifiers? [Clarity, Spec §FR-009, Clarifications]
- [x] CHK008 - Is "threat model and tests aligned" defined as a machine-checkable relation between guide rows and register tests? [Clarity, Spec §FR-006]
- [x] CHK009 - Is the encryption scope (this Windows account, normally this computer, roaming profile caveat) stated precisely? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK010 - Are provider-side retention statements consistent with the provider privacy notice rather than restated? [Consistency, Spec §Non-goals]
- [x] CHK011 - Do the guide and docs/security.md avoid duplicated authority (pointer only)? [Consistency, Spec §FR-011]
- [x] CHK012 - Is the extension of threat-register test discovery consistent with its existing negative tests? [Consistency, Spec §NFR-002]

## Acceptance Criteria Quality

- [x] CHK013 - Are SC-001..SC-005 measurable by the checkers without human judgement? [Measurability, Spec §SC-001..SC-005]

## Scenario Coverage

- [x] CHK014 - Is the "no request on reopen or resume, no consent granted on the person's behalf" scenario covered by a threat and tests? [Coverage, Spec §FR-007]
- [x] CHK015 - Are human-control requirements (person-only deletion confirmation, person-only consent) reflected? [Coverage, Gap]
- [x] CHK016 - Is durable accounting across restarts (no duplicate charge without acknowledgement) covered? [Coverage, Spec §FR-007]

## Edge Case Coverage

- [x] CHK017 - Are the cipher-unavailable, roaming-profile, open-threat and older-transcript-files cases addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK018 - Is keyboard access of the transcript controls addressed or delegated to the controls' own feature? [Gap, Accessibility]
- [x] CHK019 - Are no-network and offline constraints for the checkers stated? [Non-Functional, Spec §NFR-001]

## Dependencies & Assumptions

- [x] CHK020 - Is the divergence from the unrecorded predecessor chain documented? [Dependency, Spec §Divergence note]
- [x] CHK021 - Is the decision to leave planned threats T01 and T20 unchanged justified? [Assumption, Spec §Clarifications]

## Notes

- Generated 2026-12-01 at standard depth for reviewer use. All items left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; automated evidence only; owner-pending human checks labelled; divergences recorded in each feature's evidence
