# Revision Specialist Requirements Quality Checklist: MG-217

**Purpose**: Reviewer-owned unit tests for the MG-217 requirements (minimal patches, locked data untouched, rejection of score regressions per constraints, variant comparison, user intent, offline default, provenance, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the implementation is complete. Generated unchecked; `/speckit-implement` reads but never toggles these markers.

## Requirement Completeness

- [ ] CHK001 - Is "minimal patch" defined exactly (one track, the finding's bars, planned engine, new seed)? [Completeness, Spec §FR-001, Clarifications]
- [ ] CHK002 - Are all acceptance conditions of a patch listed (window-only change, reduced deviation, distinctness, no guarded regression)? [Completeness, Spec §FR-002, §FR-003]
- [ ] CHK003 - Are all skip reasons enumerated (track-wide, locked, protected, locked section, section crossing, no engine)? [Completeness, Spec §FR-005, Clarifications]
- [ ] CHK004 - Are the error codes for bad requests, empty critiques and infeasible runs specified? [Completeness, Spec §US1, §Edge Cases]

## Requirement Clarity

- [ ] CHK005 - Is "regression" defined with an objective scale, a tolerance and the unknown-value case? [Clarity, Clarifications]
- [ ] CHK006 - Are the default guarded objectives (registry advisory bands of the critic's metrics) unambiguous? [Clarity, Clarifications]
- [ ] CHK007 - Is the track choice for bar findings defined, including ties? [Clarity, Clarifications]
- [ ] CHK008 - Is the comparison order of kept variants (front, preference, remaining deviation) stated? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK009 - Is "the plan is not changed" consistent with the patch being a regeneration transaction? [Consistency, Spec §US4]
- [ ] CHK010 - Is the re-measurement of the deviation consistent with how the critic measured it (same metric, kind and bars)? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [ ] CHK011 - Can SC-001 be verified by independent recount and re-localization? [Measurability, Spec §SC-001]
- [ ] CHK012 - Is the pinned-objective demonstration of SC-002 defined so that a rejection is guaranteed to be observable? [Measurability, Spec §SC-002]
- [ ] CHK013 - Is SC-003 (0 locked notes changed) stated for patches, staging and approval? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK014 - Is the behaviour defined when every attempt is rejected or every finding is skipped? [Exception Flow, Spec §Edge Cases]
- [ ] CHK015 - Is a locked note inside a patched window covered (survival, not refusal)? [Edge Case, Spec §US4]
- [ ] CHK016 - Are track-wide findings explicitly excluded with a reason? [Scope, Spec §US4]

## Non-Functional, Offline and Provenance

- [ ] CHK017 - Are the bounds (findings, kept patches, attempts) quantified? [Non-Functional, Spec §FR-007]
- [ ] CHK018 - Is it explicit that the specialist is offline, deterministic, uses no provider and applies nothing without approval? [Coverage, Spec §FR-006, §FR-007]
- [ ] CHK019 - Is the register statement for MG-217 (no external source needed) and the MG-274 citation recorded? [Provenance, Spec §Assumptions]

## Evidence and Regression

- [ ] CHK020 - Are red-phase and feature-check evidence paths specified? [Traceability, plan.md]
- [ ] CHK021 - Is preservation of existing Debug, Release and core-only suites an acceptance criterion? [Regression, Spec §SC-004]

## Notes

- Reviewer-owned; items intentionally left unchecked for the lead.
