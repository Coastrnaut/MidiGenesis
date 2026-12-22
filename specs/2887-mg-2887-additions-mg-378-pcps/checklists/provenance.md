# Provenance Requirements Quality Checklist: MG-2887 Edited AI draft tracked

**Purpose**: Review the attribution requirements before tasks and implementation
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 Are all facts the approval attributes listed (author, operation, provider, draft version, draft fingerprint, edited)? [Completeness, Spec §US1]
- [x] CHK002 Is it stated that the link is stored in the same transaction as the version? [Completeness, Spec §FR-002]
- [x] CHK003 Are the kinds that may carry a draft source named, and the others refused with a named code? [Completeness, Spec §FR-001]

## Requirement Clarity

- [x] CHK004 Is "edited before approval" defined by a concrete comparison (content fingerprints)? [Clarity, Spec §Clarifications]
- [x] CHK005 Is the stored record key named and its shape defined? [Clarity, Contract]
- [x] CHK006 Is the behaviour defined when the draft version is later gone? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK007 Is the provider rule consistent with MG-378 (optional, approvals and agent patches only)? [Consistency, Spec §Clarifications]
- [x] CHK008 Do the refusals agree between staging and committing? [Consistency, Contract]

## Acceptance Criteria Quality

- [x] CHK009 Are SC-001..SC-003 countable in the MG-378 fixture? [Measurability, Spec §SC-001]
- [x] CHK010 Are planted faults named (edited against the wrong version, draft source accepted on a manual edit)? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK011 Is the unchanged-approval case covered (edited = no)? [Coverage, Spec §US1]
- [x] CHK012 Are a missing draft version and a damaged stored field covered? [Edge Case, Spec §US2]
- [x] CHK013 Are drafts on another branch, the same branch and a person's own draft covered? [Edge Case, Spec §Edge Cases]
- [x] CHK014 Are undo, redo, restore and merge stated to carry no draft source? [Coverage, Spec §Edge Cases]

## Non-Functional, Compatibility and Privacy

- [x] CHK015 Is it required that records without the field keep their exact bytes? [Compatibility, Spec §FR-005]
- [x] CHK016 Is it required that no prompt, transcript or credential is stored, with a check over every stored record? [Privacy, Spec §FR-004, US1]
- [x] CHK017 Is the dependency on MG-378's attribution and MG-1236's optional-key pattern named, with MG-378's folder unedited? [Dependency, Contract]
- [x] CHK018 Is the studio display explicitly out of scope? [Scope, Spec §Clarifications]
