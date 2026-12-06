# Parity Requirements Quality Checklist: MG-893

**Purpose**: Requirements quality for the export seam, the audit reasons and the parked consent scope
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement-quality item met; `/speckit-implement` reads these markers only.

## Requirement Completeness

- [x] CHK001 Is the exact effect of `--originality-screen` on the bundle (which option, which sources, which outcome) specified? [Completeness, Spec §FR-001]
- [x] CHK002 Is the behaviour for a non-package format specified with its exit code and diagnostic code? [Completeness, Spec §FR-001]
- [x] CHK003 Is the dry-run behaviour with the option specified? [Coverage, Spec §Edge Cases]
- [x] CHK004 Are both failure modes of the audit reason (missing and stale) specified? [Completeness, Spec §FR-005]
- [x] CHK005 Is the place where a kept reason is recorded named? [Completeness, Spec §Clarifications]
- [x] CHK006 Are the generated documents to refresh listed? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK007 Is "disagreement row" defined precisely enough to decide each row (audit names a studio command the map does not show as a seam on it)? [Clarity, Spec §Key Entities]
- [x] CHK008 Is the rule for correcting a map versus keeping a reason stated? [Clarity, Spec §Clarifications]
- [x] CHK009 Is "the same bundle" defined as byte equality of every file? [Clarity, Spec §SC-001]

## Requirement Consistency

- [x] CHK010 Is FR-002 (no change without the option) consistent with FR-003 (export becomes a seam)? [Consistency]
- [x] CHK011 Is the parked consent scope stated consistently in Clarifications, FR-004 and Assumptions? [Consistency, Spec §FR-004]

## Acceptance Criteria Quality

- [x] CHK012 Is SC-003 countable (rows corrected, rows kept, stale reasons)? [Measurability, Spec §SC-003]
- [x] CHK013 Does every user story name its independent test? [Acceptance Criteria]

## Scenario and Edge Case Coverage

- [x] CHK014 Is the song without screen material addressed (documented `not_screened`, never a guessed result)? [Edge Case, Spec §Edge Cases]
- [x] CHK015 Are planted negative scenarios required for the parity check (missing reason, stale reason)? [Coverage, Spec §US3]

## Non-Functional, Dependencies and Assumptions

- [x] CHK016 Is the offline / no-provider constraint stated? [Non-Functional, Spec §Assumptions]
- [x] CHK017 Is the security reason for parking the consent store and the condition for pass (split id or lead re-scope) documented? [Assumption, Spec §Clarifications]
- [x] CHK018 Is the assumption that a workspace revision stores no compose request sourced? [Assumption, Spec §Assumptions]

## Review 2026-12-06

All 18 items reviewed against spec, plan and contract after the spec fixes of this step (US3 story text, FR-001 diagnostic code and not_screened outcome, SC-003 counts); 18/18 met.
