# Import Safety Requirements Checklist: MG-333 Legacy import

**Purpose**: Reviewer-owned unit tests for the import requirements (originals untouched, hash oracle, unsupported
fields, journal recovery, cleanup, provenance privacy, Qt-free core).
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement quality satisfied; it does not mean implementation is complete.
Generated unchecked (Standard depth, reviewer audience).

## Requirement Completeness

- [ ] CHK001 - Is "never writes the source" stated for both successful and refused imports, including the source's folder? [Completeness, Spec §FR-001, §SC-002]
- [ ] CHK002 - Are all four legacy inputs (project, MIDI, plan, journal) given acceptance scenarios? [Coverage, Spec §US1-§US4]
- [ ] CHK003 - Is the recorded provenance (format, file name, source hash) specified for every imported version, including the recovery branch? [Completeness, Spec §FR-007]
- [ ] CHK004 - Are the documented unsupported fields enumerated per format for users? [Completeness, Spec §FR-010]

## Requirement Clarity

- [ ] CHK005 - Is the hash-equality oracle defined precisely (which reader, which hash)? [Clarity, Spec §FR-002, §SC-001]
- [ ] CHK006 - Is "unsupported field" defined by an objective rule rather than a list? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Is "last complete snapshot" defined for journals with torn tails? [Clarity, Spec §US4]
- [ ] CHK008 - Is the MGL seed default stated? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK009 - Are the empty-target rules consistent with the MG-332 create command? [Consistency, Spec §Edge Cases]
- [ ] CHK010 - Does the journal-to-draft-branch rule agree with "no automatic merge" and the history rules of autocreator.md section 5? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [ ] CHK011 - Is "byte-identical roundtrip" limited to canonical v1 projects and is "canonical" defined? [Measurability, Spec §SC-003]
- [ ] CHK012 - Can "0 silent drops" be verified against an independent fixture? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are refusal paths (unreadable, wrong format, failed content hash, invalid IDs, plan errors) each specified with their outcome? [Exception Flow, Spec §Edge Cases]
- [ ] CHK014 - Is cleanup after a failure part-way through specified, distinguishing a pre-existing empty directory from one the import created? [Recovery, Spec §FR-008]
- [ ] CHK015 - Is a source located inside the target directory addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 - Are locked notes or tracks in a legacy project addressed (do they arrive locked)? [Gap]

## Non-Functional

- [ ] CHK017 - Is recording only the file name (no directories or user-profile paths) stated as a privacy requirement? [Privacy, Spec §FR-007]
- [ ] CHK018 - Is the Qt-free availability of the import core stated and verifiable in the core-only build? [Architecture, Spec §FR-009]
- [ ] CHK019 - Are size limits for sources specified? [Clarity, Spec §Clarifications]

## Dependencies and Assumptions

- [ ] CHK020 - Is the assumption that the legacy readers are unchanged oracles documented? [Assumption, Spec §Assumptions]
- [ ] CHK021 - Are non-goals (batch import, archive import, undo history) explicit? [Scope, Spec §Assumptions]

## Notes

- `/speckit-implement` reads this checklist's state but never changes markers; the lead reviews.
