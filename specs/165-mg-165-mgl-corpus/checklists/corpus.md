# Corpus Requirements Quality Checklist: MG-165 MGL corpus

**Purpose**: Reviewer-owned audit of requirement completeness, clarity and testability (depth: standard; audience: lead reviewer)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean implementation is done.
`/speckit-implement` reads checklist state but does not modify markers.

## Requirement Completeness

- [x] CHK001 - Are the minimum counts of songs, exercises and genre families specified? [Completeness, Spec §FR-001]
- [x] CHK002 - Are all manifest fields and their constraints specified? [Completeness, Spec §FR-003, data-model]
- [x] CHK003 - Is the per-plan proof sequence (validate, canonical, compile, reproduce) complete? [Completeness, Spec §FR-002]

## Requirement Clarity

- [x] CHK004 - Is "five minutes" quantified with bounds and a defined measuring method? [Clarity, Spec §Clarifications]
- [x] CHK005 - Is "validate" defined (errors, warnings, notes)? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is the reproduction fingerprint defined independently of file line endings? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK007 - Are corpus plans required to use only realized constructs consistent with the MG-164 matrix? [Consistency, Gap]
- [x] CHK008 - Is the pin-update procedure consistent with "preserve historical gates"? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK009 - Can "no copyrighted fixtures" be assessed by objective guards plus a recorded provenance statement? [Measurability, Spec §FR-004]
- [x] CHK010 - Are the guards' limits (cannot prove non-infringement) stated honestly? [Clarity, research R-165-3]

## Coverage, Security, Licensing, Evidence

- [x] CHK011 - Are genre families and techniques enumerated so coverage can be reviewed? [Coverage, research R-165-1]
- [x] CHK012 - Is the absence of lyrics, URLs, paths and artist references required? [Security/Licensing, Spec §FR-004]
- [x] CHK013 - Is the offline/no-network constraint stated for corpus checks? [Security, Spec §FR-005]
- [x] CHK014 - Is lock behaviour out of scope (corpus plans never edit locked material) stated or implied? [Gap]
- [x] CHK015 - Are evidence expectations (red phase, Debug/Release/core gates, raw logs) defined? [Traceability, plan]
- [x] CHK016 - Are existing fixtures required to remain unchanged? [Regression, Spec §FR-005]
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked the provenance statement, the honest limit that guards cannot prove non-infringement, and line-ending-independent SMF pins; corpus checks never edit compositions (CHK014).
