# Workspace Report Requirements Checklist: Proposal decision and change kind (MG-3014)

**Purpose**: Unit tests for the requirements of the read-only proposal report (workspace rules, oracle coverage, classification)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it says nothing about implementation.

## Requirement Completeness

- [x] CHK001 - Are all six change kinds defined with rules that are mutually exclusive and cover every diff? [Completeness, Spec §FR-002]
- [x] CHK002 - Is the set of "sound" track fields enumerated, and is every other track field assigned to a kind? [Completeness, Spec §FR-002, Assumptions]
- [x] CHK003 - Is the base used for the comparison defined, including the fallback and the case where no base exists? [Completeness, Spec §FR-002, Clarifications]
- [x] CHK004 - Is the source of the decision field (latest decision record) stated? [Completeness, Spec §FR-001]
- [x] CHK005 - Are the counts behind the change kind defined, with a deterministic order? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK006 - Is it unambiguous that an accepted proposal's change kind describes the candidate against its base, not later commits? [Clarity, Spec §FR-004]
- [x] CHK007 - Is "unknown" defined with the reasons it may carry, so that no guess is possible? [Clarity, Spec §FR-002, Edge Cases]

## Requirement Consistency

- [x] CHK008 - Are the surfaces in FR-005 consistent with the user stories and the success criteria (no surface named that does not exist)? [Consistency, Spec §FR-005, §SC-003]
- [x] CHK009 - Is the treatment of a track rename consistent between Clarifications, Assumptions and FR-002? [Consistency]

## Workspace Rules

- [x] CHK010 - Is the read-only rule stated measurably (version and event counts unchanged)? [Measurability, Spec §FR-006, §SC-004]
- [x] CHK011 - Is it stated that no stored field is added, so stored projects and old records replay unchanged and take the old route? [Completeness, Spec §Assumptions, Edge Cases]
- [x] CHK012 - Are existing output fields, the `--state` filter and refusal codes required to stay unchanged? [Completeness, Spec §FR-006]
- [x] CHK013 - Is the report's content limited to ids, counts and field names (no transcripts or credentials)? [Privacy, Spec §FR-006]

## Acceptance Criteria Quality

- [x] CHK014 - Does every acceptance sentence have a planted case the test must reject? [Measurability, Spec §SC-002]
- [x] CHK015 - Are the test names given for each success criterion? [Traceability, Spec §SC-001..SC-003]

## Scope

- [x] CHK016 - Are the studio window part (split) and staleness (MG-3050) explicitly out of this feature's scope? [Scope, Spec §FR-005, Assumptions]
