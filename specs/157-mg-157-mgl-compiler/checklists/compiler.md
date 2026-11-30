# Compiler Requirements Quality Checklist: MG-157 MGL compiler

**Purpose**: Reviewer-owned audit of requirement completeness, clarity and testability (depth: standard; audience: lead reviewer)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean implementation is done.
`/speckit-implement` reads checklist state but does not modify markers.

## Requirement Completeness

- [x] CHK001 - Is "no duplicate score data model" stated as a requirement with an objective criterion (what the result may and may not contain)? [Completeness, Spec §FR-002]
- [x] CHK002 - Is "canonical MIDI" defined precisely enough (which writer, which inputs) to compare bytes? [Completeness, Spec §Clarifications]
- [x] CHK003 - Are all validation stages that can refuse a compile enumerated? [Completeness, Spec §FR-001]
- [x] CHK004 - Is the handling of every plan field either realized or reported as unrealized, with no field left unspecified? [Completeness, Spec §FR-008]
- [x] CHK005 - Are the composition metadata keys and the excluded (time/build-dependent) data specified? [Completeness, Spec §FR-013]

## Requirement Clarity

- [x] CHK006 - Is the seeding scheme (stream names per track and section) specified unambiguously? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is the clipping rule for engine notes outside a section defined exactly (start and end handling)? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is note id allocation order specified so ids are reproducible? [Clarity, Spec §Clarifications]
- [x] CHK009 - Is the register/instrument range fallback for engine inputs stated? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK010 - Are lock rules for recompile consistent with the MG-152 harmony and MG-155 patch lock rules? [Consistency, Spec §FR-010]
- [x] CHK011 - Is the request projection's loss reporting consistent with the compiler's unrealized-intent reporting? [Consistency, Spec §FR-008, §FR-009]

## Acceptance Criteria Quality

- [x] CHK012 - Can SC-001 be checked against an oracle written independently of the implementation? [Measurability, Spec §SC-001]
- [x] CHK013 - Is the number of repeated compiles and seeds for the stability criterion fixed? [Measurability, Spec §SC-002]
- [x] CHK014 - Is source-map coverage measurable as "exactly one entry" per output element? [Measurability, Spec §SC-003]

## Scenario & Edge Case Coverage

- [x] CHK015 - Are plans without sections, harmony or key covered by requirements? [Coverage, Spec §Edge Cases]
- [x] CHK016 - Are engine failures and over-limit outputs specified as typed refusals? [Coverage, Exception Flow]
- [x] CHK017 - Is behaviour for a base composition with a different time map specified? [Coverage, Spec §Clarifications]
- [x] CHK018 - Are pickup, meter-change and non-default PPQ plans covered? [Coverage, Spec §Edge Cases]

## Non-Functional, Security & Dependencies

- [x] CHK019 - Is the offline/no-I/O constraint stated, with no networking path or provider involved? [Security, Spec §FR-011]
- [x] CHK020 - Is the dependency boundary (core only, no Qt; generators called not modified) documented? [Dependency, Spec §Assumptions]
- [x] CHK021 - Is a performance bound stated for compiling the reference plan? [Gap, Plan §Performance Goals]
- [x] CHK022 - Are licence/provenance constraints addressed (no copied music, original fixtures, MIT preserved)? [Assumption, Gap]

## Evidence & Regression

- [x] CHK023 - Is preservation of historical fixtures, canonical JSON and diagnostics required explicitly? [Regression, Spec §FR-012]
- [x] CHK024 - Is the evidence to store (raw logs, exit codes, test counts for Debug/Release/core) specified? [Traceability, Spec §SC-006]

- Lead review 2026-11-30 (lead session, independent of the implementing agent, not a human): items re-read against spec, plan and research; spot checks of documented limits (regression-lock digest vs hand-computed oracle, heuristic preview bound, lost chord locks on decompile, canon search bound, unverified GM1 key map); all items confirmed.
