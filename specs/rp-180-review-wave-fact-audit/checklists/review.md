# Review Requirements Checklist: Second review wave and fact audit (RP-180)

**Purpose**: Unit tests for the requirements on metering, evidence counting, fact-audit coverage, referee coverage and
disclosure
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Budget and metering

- [x] CHK001 Are all spend limits (pass, per referee, shared lead/data/verifier bucket, daily floor) stated as numbers? [Clarity, Spec §FR-003]
- [x] CHK002 Is it specified that every index call, including free lookups, is logged in a pass-specific log? [Completeness, Spec §FR-003, SC-005]
- [x] CHK003 Is the behaviour when a cap or the daily floor is reached defined, including which works stay uncovered? [Edge Case, Spec §Edge Cases]
- [x] CHK004 Are key-handling rules (bearer header only, never printed or logged) stated? [Completeness, Spec §FR-003]
- [x] CHK005 Are the per-call prices the caps rely on recorded as assumptions with their source? [Assumption, Spec §Assumptions]

## Citation-health data

- [x] CHK006 Is "counted source" defined so the set of works receiving citing-work lookups is unambiguous? [Clarity, Spec §Clarifications, FR-002]
- [x] CHK007 Is "recent" citing work quantified? [Clarity, Spec §FR-002]
- [x] CHK008 Is the acceptance rule for a version of record stated, with the fallback when it does not match? [Clarity, Spec §FR-001, Edge Cases]
- [x] CHK009 Is the required action for a retracted cited work specified? [Coverage, Spec §US1 AC2]
- [x] CHK010 Are works without a resolvable identifier covered by a requirement? [Coverage, Spec §FR-001]

## Evidence counting

- [x] CHK011 Is it required that new links count only after an independent verification with verdict "supports"? [Consistency, Spec §FR-007]
- [x] CHK012 Is the treatment of partial or contrary candidates specified? [Completeness, Spec §FR-007]
- [x] CHK013 Is the conflict rule when two verifiers disagree defined? [Edge Case, Spec §Edge Cases]
- [x] CHK014 Is it stated that no claim or reason may be dropped? [Completeness, Spec §FR-008]

## Fact-audit coverage

- [x] CHK015 Are the kinds of statements to audit (numbers, attributed findings, code statements) enumerated? [Completeness, Spec §FR-004]
- [x] CHK016 Is the verdict vocabulary fixed and does each verdict require a named source? [Clarity, Spec §FR-004]
- [x] CHK017 Is coverage measurable (every section audited, every wrong statement fixed or justified)? [Measurability, Spec §SC-002]
- [x] CHK018 Is it specified how a fact fix that changes a claim's wording is recorded in the claim files? [Gap, Spec §FR-005]
- [x] CHK019 Is the rule that measured results change only to match their committed source stated? [Consistency, Spec §FR-005, FR-011]
- [x] CHK020 Is the handling of statements whose source is not in the repository defined? [Edge Case, Spec §Edge Cases]

## Referee coverage

- [x] CHK021 Are the five referee lenses named and distinct from the RP-179 panel? [Clarity, Spec §Context, US3]
- [x] CHK022 Is per-claim referee coverage quantified? [Measurability, Spec §SC-003, Clarifications]
- [x] CHK023 Are the required report parts (objection target, severity, prior status, evidence, proposed answer) listed? [Completeness, Spec §FR-006]
- [x] CHK024 Is the treatment of objections that repeat RP-179 objections defined? [Consistency, Spec §Edge Cases, FR-008]

## Disclosure and constraints

- [x] CHK025 Is it required that the manuscript states the review waves and audit were done by LLM agents? [Completeness, Spec §FR-010]
- [x] CHK026 Are the access constraints (open access only, no bypass, no Semantic Scholar, quote length) stated? [Completeness, Spec §FR-011]
- [x] CHK027 Is the attribution of measured results to the pinned build stated? [Consistency, Spec §FR-011]
- [x] CHK028 Are ledger, task and status updates required as work lands? [Completeness, Spec §FR-012]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
