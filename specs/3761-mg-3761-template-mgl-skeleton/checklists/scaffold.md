# Scaffold Requirements Quality Checklist: template MGL skeleton

**Purpose**: Unit tests for the requirements of MG-3761 (grammar compatibility, safety, determinism, evidence)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirements-quality item satisfied, not that code is done.

## Requirement Completeness

- [x] CHK001 - Is every part of the skeleton (title, key, tempo, metre, sections, harmony, tracks) specified? [Completeness, Spec §Clarifications]
- [x] CHK002 - Is the handling of historical templates without roles defined? [Coverage, Spec §Clarifications]

## Requirement Clarity

- [x] CHK003 - Is the engine choice per role defined? [Clarity, Spec §Clarifications]
- [x] CHK004 - Is the command's input, output and error behaviour specified? [Clarity, Spec §FR-004, Contracts]

## Compatibility and Determinism

- [x] CHK005 - Is the text required to be canonical (format check accepts it)? [Consistency, Spec §Clarifications]
- [x] CHK006 - Is the output deterministic for one template and key (no seed or time in it)? [Clarity, Plan §Design]

## Acceptance and Evidence

- [x] CHK007 - Can 'validates for every template' be measured over the whole catalog? [Measurability, Spec §SC-001]
- [x] CHK008 - Are the tests that carry the evidence named? [Traceability, Plan §Evidence]

## Notes

- `/speckit-implement` reads these markers but does not change them.
