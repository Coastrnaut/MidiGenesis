# Provenance Requirements Checklist: MG-3686

**Purpose**: review the quality of the provenance requirements before tasks and implementation
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Marking an item `[x]` means the reviewing agent found that the requirements meet it. It does not mean the work is
implemented. Each item was reviewed against spec.md, plan.md and contracts/provenance.md on 2026-12-18.

## Record Completeness

- [x] CHK001 Does the spec list every field the ledger acceptance names (brief and prompt hashes, arm, CLI version, reply sha256, transformations with before and after hashes, credited export)? [Completeness, Spec §FR-003]
- [x] CHK002 Is the point at which the record is written ("before any morph") defined in a way that can be checked? [Clarity, Spec §FR-002] The post-step writes it before it returns, and no morph can start earlier.
- [x] CHK003 Are step records for later parents specified, with a link to the previous record? [Completeness, Spec §FR-004]
- [x] CHK004 Is the record's own integrity (its seal) defined? [Completeness, Contract]

## No Invented Values

- [x] CHK005 Is every field that cannot be read required to be `unknown` and listed, never filled from a default? [Clarity, Spec §US1-2, §FR-003]
- [x] CHK006 Is the historical transform defined only by a byte match, with no inference from diffs or titles? [Clarity, Spec §FR-008]
- [x] CHK007 Is the makers statement fixed text with a cited source, and can it change only by an owner decision? [Assumption, Spec §Assumptions]

## Refusal Scope

- [x] CHK008 Is each refusal and quarantine code named, with the condition that triggers it? [Clarity, Spec §FR-006, §FR-007]
- [x] CHK009 Is the treatment of O parents and legacy step records stated so they are never refused? [Coverage, Spec §US2-5, §US2-6]
- [x] CHK010 Is the default for a missing record on non-factory contracts consistent between the spec, the clarifications and the contract? [Consistency, Spec §FR-006, Clarifications]
- [x] CHK011 Is the reprover's treatment of older attempts without a record defined, so they are not quarantined? [Edge Case, Spec §FR-007]

## No Number Moves

- [x] CHK012 Does the spec state that no score, verdict, MIDI byte or post.json byte changes? [Completeness, Spec §FR-009, §SC-004]
- [x] CHK013 Is the record kept out of post.json, so that re-proof comparisons stay byte-identical? [Consistency, Spec §FR-002, Plan R1]

## Qt-free, Offline, Privacy

- [x] CHK014 Are the Qt-free and no-network constraints stated? [Non-Functional, Spec §FR-010]
- [x] CHK015 Is it stated that records over real titles stay private and only synthetic fixtures are committed? [Non-Functional, Spec §FR-011]
- [x] CHK016 Is the holdout-path refusal stated for the historical inventory? [Edge Case, Spec §Edge Cases]

## Scope

- [x] CHK017 Are R10-8 and O-5 explicitly excluded? [Scope, Spec §Input, §Assumptions]
- [x] CHK018 Is wiring Music's experiment scripts to the step command declared out of scope? [Scope, Spec §Assumptions]

## Backfill review (2026-12-18, research and data model)

- [x] CHK019 Is every design decision and clarification recorded with its rationale and the rejected alternative? [Traceability, research.md]
- [x] CHK020 Are the forward, step and historical records, the anchor and the inventory each defined with their rules? [Completeness, data-model.md, Spec §FR-001..§FR-008]
- [x] CHK021 Are the check results (ok, provenance_changed, provenance_mismatch, provenance_chain) named the same in spec, contract and data model? [Consistency, Spec §FR-005, contracts/provenance.md]
- [x] CHK022 Are the accept classes and refusal conditions stated identically in spec, contract and data model? [Consistency, Spec §FR-006]
- [x] CHK023 Are the record fields the contract adds beyond FR-003 (flags, operation) defined where they are used? [Clarity, contracts/provenance.md, data-model.md]
- [x] CHK024 Is the step-record chain relationship (parent seal, after pair credited) stated? [Clarity, Spec §FR-004, data-model.md]

## Notes

- Fixed during review: CHK010. Requiring a record for every parent by default would have refused Music's existing
  contracts, which carry no parent id. The spec now refuses `provenance_missing` by default only for the factory
  cohort; `--require-provenance` opts in for everything else.
