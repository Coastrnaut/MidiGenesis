# Requirements Quality Checklist: Refused plan retention (MG-624)

**Purpose**: Reviewer audit of the quality of the MG-624 requirements (retention, privacy, human control, no resend)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is complete. Generated items are left unchecked for the lead.

## Requirement Completeness

- [x] CHK001 - Is it specified which reply's MGL text is kept when both the first reply and the repair reply fail? [Completeness, Spec §Clarifications, FR-001]
- [x] CHK002 - Is the behaviour defined for a refused reply that contains no extractable MGL or exceeds the size bound? [Completeness, Spec §US1 AS2, FR-002]
- [x] CHK003 - Are the requirements explicit that the text is stored before the refusal is displayed and in the same unit as the reasons? [Completeness, Spec §FR-001]
- [x] CHK004 - Are the repair outcomes (still invalid, valid) both specified with their stored records? [Completeness, Spec §US2, FR-004]
- [x] CHK005 - Is the harness output for a refused aisong run specified (what is reported about the kept text)? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK006 - Is "the text the reason line numbers point into" defined measurably (line within the stored text)? [Clarity, Spec §SC-001]
- [x] CHK007 - Is "same retention and privacy as other drafts" translated into concrete retention, backup and credential rules? [Clarity, Spec §Assumptions]
- [x] CHK008 - Is "excluded from the portable archive by default" defined including how the exclusion is visible to the person and how to include it? [Clarity, Spec §FR-006]
- [x] CHK009 - Is "repaired by the person" provenance distinguished from model output in all places a plan source is shown? [Clarity, Spec §US2 AS2]

## Requirement Consistency

- [x] CHK010 - Is keeping the refused MGL consistent with the MG-593 rule that raw replies are never stored? [Consistency, Spec §FR-002]
- [x] CHK011 - Are local backups (keep) and portable archives (exclude) consistent with the transcript policy and with each other? [Consistency, Spec §FR-006]
- [x] CHK012 - Does a passing repair reuse the existing review/approval path without a second approval authority? [Consistency, Spec §FR-004, FR-009]

## Acceptance Criteria Quality

- [x] CHK013 - Can "nothing is resent automatically" be objectively measured (provider request counts per scenario)? [Measurability, Spec §SC-003]
- [x] CHK014 - Are archive acceptance criteria measurable for both the default and the explicit include? [Measurability, Spec §SC-002]

## Scenario Coverage

- [x] CHK015 - Are reopen-after-refusal requirements defined (no contact, refusal shown, text viewable)? [Coverage, Spec §US1 AS3]
- [x] CHK016 - Are requirements defined for viewing a refused attempt whose text is absent in an imported archive copy? [Coverage, Spec §FR-003]
- [x] CHK017 - Is the non-person actor (role, system, MCP) repair attempt covered? [Coverage, Spec §US2 AS4]

## Edge Case Coverage

- [x] CHK018 - Are read-only workspace, store failure, unknown/not-refused attempt and oversize/empty repair text addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK019 - Is the case of a local-only text also referenced by a checkpoint draft addressed for the archive exclusion? [Edge Case, Spec §FR-006]

## Non-Functional Requirements

- [x] CHK020 - Is the absence of any network contact for view/check/repair stated as a requirement? [Security, Spec §FR-005]
- [x] CHK021 - Are keyboard access and non-colour cues required for the refused-plan view? [Accessibility, Spec §FR-007]
- [x] CHK022 - Is the storage bound per refusal/repair stated? [Durability, Spec §FR-002]
- [x] CHK023 - Are lock/revision invariants stated as unaffected (repair touches no revision until approval)? [Gap, Spec §FR-009]

## Dependencies & Assumptions

- [x] CHK024 - Is the predecessor (MG-623) divergence and the MG-614 shared-file overlap documented? [Dependency, Spec §Predecessor divergence]
- [x] CHK025 - Are prior regression expectations (accepted/offline plans, repair-turn limit, uncertain requests, archive manifest format) listed? [Assumption, Spec §FR-009]
- [x] CHK026 - Is the evidence trail (research EP-26, register row) cited for the acceptance? [Traceability, Spec §Evidence]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
