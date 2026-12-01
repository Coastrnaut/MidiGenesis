# Import Safety Requirements Checklist: MG-333 Legacy import

**Purpose**: Reviewer-owned unit tests for the import requirements (originals untouched, hash oracle, unsupported
fields, journal recovery, cleanup, provenance privacy, Qt-free core).
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement quality satisfied; it does not mean implementation is complete.
Generated unchecked (Standard depth, reviewer audience).

## Requirement Completeness

- [x] CHK001 - Is "never writes the source" stated for both successful and refused imports, including the source's folder? [Completeness, Spec §FR-001, §SC-002]
- [x] CHK002 - Are all four legacy inputs (project, MIDI, plan, journal) given acceptance scenarios? [Coverage, Spec §US1-§US4]
- [x] CHK003 - Is the recorded provenance (format, file name, source hash) specified for every imported version, including the recovery branch? [Completeness, Spec §FR-007]
- [x] CHK004 - Are the documented unsupported fields enumerated per format for users? [Completeness, Spec §FR-010]

## Requirement Clarity

- [x] CHK005 - Is the hash-equality oracle defined precisely (which reader, which hash)? [Clarity, Spec §FR-002, §SC-001]
- [x] CHK006 - Is "unsupported field" defined by an objective rule rather than a list? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is "last complete snapshot" defined for journals with torn tails? [Clarity, Spec §US4]
- [x] CHK008 - Is the MGL seed default stated? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK009 - Are the empty-target rules consistent with the MG-332 create command? [Consistency, Spec §Edge Cases]
- [x] CHK010 - Does the journal-to-draft-branch rule agree with "no automatic merge" and the history rules of autocreator.md section 5? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [x] CHK011 - Is "byte-identical roundtrip" limited to canonical v1 projects and is "canonical" defined? [Measurability, Spec §SC-003]
- [x] CHK012 - Can "0 silent drops" be verified against an independent fixture? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are refusal paths (unreadable, wrong format, failed content hash, invalid IDs, plan errors) each specified with their outcome? [Exception Flow, Spec §Edge Cases]
- [x] CHK014 - Is cleanup after a failure part-way through specified, distinguishing a pre-existing empty directory from one the import created? [Recovery, Spec §FR-008]
- [x] CHK015 - Is a source located inside the target directory addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Are locked notes or tracks in a legacy project addressed (do they arrive locked)? [Gap]

## Non-Functional

- [x] CHK017 - Is recording only the file name (no directories or user-profile paths) stated as a privacy requirement? [Privacy, Spec §FR-007]
- [x] CHK018 - Is the Qt-free availability of the import core stated and verifiable in the core-only build? [Architecture, Spec §FR-009]
- [x] CHK019 - Are size limits for sources specified? [Clarity, Spec §Clarifications]

## Dependencies and Assumptions

- [x] CHK020 - Is the assumption that the legacy readers are unchanged oracles documented? [Assumption, Spec §Assumptions]
- [x] CHK021 - Are non-goals (batch import, archive import, undo history) explicit? [Scope, Spec §Assumptions]

## Notes

- `/speckit-implement` reads this checklist's state but never changes markers; the lead reviews.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; locked writes, non-destructive import with hash roundtrip, rebuildable index, guarded writes and architecture rules cross-checked against the CLI/process tests.
