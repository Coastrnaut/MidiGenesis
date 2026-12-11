# Claims Requirements Quality Checklist: DAW qualification evidence, generated support table and claim check

**Purpose**: Test the written requirements for qualification evidence, the generated table, the claim rule, the version gate and the pack text before tasks and implement.
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means a reviewer judged the requirement text meets the item; it does not mean the work is done. `/speckit-implement` reads these marks and does not change them.

## Evidence

- [x] CHK001 Are all fields of a comparison summary listed, including method and raw-bundle hash? [Completeness, Spec §FR-001, data-model]
- [x] CHK002 Is the redaction of profile paths stated? [Safety, Spec §FR-001]
- [x] CHK003 Is the location of summaries and of raw reports stated, with how a clean clone gets data? [Completeness, Clarifications, FR-007]

## Table and claims

- [x] CHK004 Is the rule mapping summaries to `passed`, `failed`, `not run` defined, including which summary wins? [Clarity, Spec §FR-002, data-model]
- [x] CHK005 Is "support claim" defined in plain words a reviewer can apply without pattern knowledge? [Clarity, Spec §FR-003, Clarifications]
- [x] CHK006 Are the exemptions (not run, pending, failed wording; the generated region) stated? [Coverage, Spec §FR-003, Edge Cases]
- [x] CHK007 Is the table's exact location in the guide fixed by markers? [Clarity, Clarifications]

## Version gate

- [x] CHK008 Are the conditions for a current-version REAPER claim stated (version, findings, edit roundtrip)? [Completeness, Spec §FR-004]
- [x] CHK009 Is the treatment of older-version rows stated? [Coverage, Spec §FR-004, US2]

## Ableton and pack text

- [x] CHK010 Are the Ableton manual steps and unreadable fields listed? [Completeness, Spec §FR-005]
- [x] CHK011 Is the source of the pack's qualified-host list defined consistently with "no product reads docs"? [Consistency, Spec §FR-006, Clarifications]
- [x] CHK012 Is the standard handoff described, and are drag-and-drop and Open in REAPER excluded? [Clarity, Spec §FR-006, Clarifications]
- [x] CHK013 Is the "exported bytes unchanged" constraint stated with how it is shown? [Measurability, Spec §FR-010, SC-005]

## Safety and dependencies

- [x] CHK014 Is it stated that agents never run, install, buy or download a host and never run during quiet windows? [Safety, Spec §FR-009]
- [x] CHK015 Are planted negatives required for every check? [Coverage, Spec §FR-008]
- [x] CHK016 Are predecessors (MG-1088, MG-1089, MG-1090, MG-1020) and the S10/S16 write order named? [Dependency, Input, Assumptions]

## Review notes (2026-12-11)

All 16 met after two spec fixes: CHK004 FR-002 now states the newest-summary rule and the `passed` conditions;
CHK015 FR-008 adds the planted pack-list drift case. The rest were met as written (CHK003, CHK005, CHK007, CHK011 and
CHK012 through the clarifications).
