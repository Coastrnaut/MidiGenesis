# Shell Integration Requirements Quality Checklist: MG-406 Shell integration

**Purpose**: Reviewer gate on the quality of the MG-406 requirements (parity, preference carry-over, provider pipeline, default flip)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is complete. Items are left unchecked for the lead.

## Requirement Completeness

- [ ] CHK001 - Is the set of classic commands covered by the parity comparison defined precisely enough to be enumerated? [Completeness, Spec §FR-001, Clarifications]
- [ ] CHK002 - Are the panels covered by parity, including those consolidated by MG-399, listed or derivable? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is every per-user setting assigned to "shared" or "per shell", with none left unclassified? [Completeness, Spec §FR-003]
- [ ] CHK004 - Are all provider entry points reachable from the Studio 2.0 window enumerated for the single-factory requirement? [Completeness, Spec §FR-004]
- [ ] CHK005 - Are the steps of the end-to-end journey and the result expected at each step specified? [Completeness, Spec §US3]
- [ ] CHK006 - Is it specified where and how the parity decision and its evidence are recorded? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK007 - Is "same keys" defined for both default and overridden key sequences, including multiple sequences per command? [Clarity, Spec §FR-001]
- [ ] CHK008 - Is "reachable" defined (menu bar path, merged dock tab) rather than mere existence of an object? [Clarity, Spec §FR-001, §FR-002]
- [ ] CHK009 - Is the accepted spelling of shell names (case, both flag forms, repeated flags) specified? [Clarity, Spec §US4]

## Requirement Consistency

- [ ] CHK010 - Is the default-flip rule consistent with FR-007 (existing classic tests keep the classic studio)? [Consistency, Spec §FR-005, §FR-007]
- [ ] CHK011 - Are the shared-preference lists identical in FR-003, the Clarifications and the data model? [Consistency, Spec §FR-003]
- [ ] CHK012 - Is the treatment of dock arrangement consistent between the edge cases, FR-003 and the assumptions? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK013 - Are SC-001..SC-004 objectively countable (zero missing routes, zero key differences, table size)? [Measurability, Spec §SC-001..SC-004]
- [ ] CHK014 - Is the pass/fail condition of the parity gate stated, including the outcome when it fails? [Acceptance Criteria, Spec §Edge Cases]

## Scenario and Edge Case Coverage

- [ ] CHK015 - Are requirements defined for an unknown or missing shell name value? [Edge Case, Spec §US4]
- [ ] CHK016 - Are settings written by older builds (missing keys) addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 - Are key-override conflicts with Studio 2.0-only commands addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK018 - Is the offline (no provider) scenario for Studio 2.0 covered by a requirement? [Coverage, Spec §FR-004]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK019 - Is it stated that the migration reads or writes no credentials and puts nothing into songs? [Security, Spec §Data ownership]
- [ ] CHK020 - Is the assumption that the gate is automated (not a usability study) recorded with its limit? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but never changes the markers.
