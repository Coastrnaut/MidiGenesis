# Readiness Requirements Quality Checklist: Sanitizers, platform matrix, dependency review and walkthrough

**Purpose**: Test the written requirements for sanitizer scope, the platform matrix and the review record before tasks and implement.
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means a reviewer judged the requirement text meets the item; it does not mean the work is done. `/speckit-implement` reads these marks and does not change them.

## Sanitizer scope

- [ ] CHK001 Are the sanitizers, toolchains and configurations in scope listed exactly? [Completeness, Spec §FR-001..FR-003, Clarifications]
- [ ] CHK002 Is "representative tests" defined by a committed list and label? [Clarity, Spec §FR-002, Clarifications]
- [ ] CHK003 Are the three cell states and what each requires (log or reason) defined? [Clarity, Spec §FR-004, data-model]
- [ ] CHK004 Is the suppression rule (third-party only, reason, report id, empty default) stated? [Completeness, Spec §FR-005]
- [ ] CHK005 Is a planted defect required, and is it kept out of the product? [Coverage, Spec §FR-006]
- [ ] CHK006 Is the option's default and its refusal in Release and gate builds stated? [Safety, Spec §FR-001]
- [ ] CHK007 Is a cancelled or over-long sanitizer shard handled as "not run", never passed? [Edge Case, Edge Cases]

## Platform matrix

- [ ] CHK008 Are the four declared toolchains and the per-row fields defined? [Completeness, Spec §FR-007, data-model]
- [ ] CHK009 Is "same candidate commit" a checkable rule, including restart when the candidate changes? [Clarity, Spec §FR-007, Edge Cases]
- [ ] CHK010 Is the rule against cross-host identity claims tied to the contract? [Consistency, Spec §FR-007]
- [ ] CHK011 Are undeclared skips defined as failures? [Measurability, Spec §FR-007, SC-004]

## Review record

- [ ] CHK012 Are the dependency and licence checks named and tied to the candidate commit? [Completeness, Spec §FR-008]
- [ ] CHK013 Are the walkthrough states limited to two, with no fabricated observation and consistency with the no-participant-study rule? [Consistency, Spec §FR-009, Edge Cases]

## Safety and dependencies

- [ ] CHK014 Is it stated that jobs never touch frozen binaries or run folders and never run in quiet windows? [Safety, Spec §FR-010]
- [ ] CHK015 Is the F27 ownership of the option and CI files, with the S3 order, stated? [Dependency, Input, Assumptions]
- [ ] CHK016 Is the CI trigger (manual dispatch and candidate commit) stated so normal CI time is unchanged? [Non-Functional, Clarifications, FR-002]
