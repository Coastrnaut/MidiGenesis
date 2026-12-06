# Experiment Requirements Quality Checklist: E57 descriptive re-measurement, LLM plan vs parser-only route

**Purpose**: Unit tests for the E57 requirements (merge gate depth) before analyze and implement
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 Are every LLM arm, every stand-in (P-text, P-hint, A0-A3) and the hints each receives named? [Completeness, Spec §FR-002]
- [x] CHK002 Are the (prompt, seed) units at which stand-ins run defined? [Completeness, Spec §FR-002]
- [x] CHK003 Are the evidence files and their row contents named? [Completeness, Spec §FR-008]
- [x] CHK004 Is every X8 count stated with its value, and which one is decisive? [Completeness, Spec §FR-006, §FR-007]
- [x] CHK005 Are both controls (shuffled-brief, random valid-plan) specified with seeds, sizes and kept-plan rule? [Completeness, Spec §FR-005, Clarifications]

## Requirement Clarity

- [x] CHK006 Is "satisfied" defined per attribute with tolerances, and is the key evidence fixed to the notes-only realised key? [Clarity, Spec §FR-003]
- [x] CHK007 Are ITT and per protocol defined, including the denominator of b and c? [Clarity, Spec §FR-004, Clarifications]
- [x] CHK008 Is the derangement defined so that no prompt maps to itself and it is reproducible? [Clarity, Spec §FR-005]
- [x] CHK009 Are the four key-miss classes defined unambiguously? [Clarity, Spec §US2-4]
- [x] CHK010 Is the treatment of tempo and metre of LLM plans as by-construction checks stated? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK011 Does the outcome rule avoid intervals and p values, consistent with weight reanalysis and "support predicate: none"? [Consistency, Spec §FR-007]
- [x] CHK012 Is "never pooled or compared across providers" stated consistently for comparisons, controls and stand-in pairing (Qwen-seed stand-ins)? [Consistency, Spec §FR-005, US2]
- [x] CHK013 Do the X8 values in FR-006 match the entry's design text (b = 10, c = 2, 20/30)? [Consistency]
- [x] CHK014 Is the evidence-build prompt grammar (never Round1) named in the requirements as the entry demands? [Consistency, Spec §FR-006]

## Scenario and Edge Case Coverage

- [x] CHK015 Are crash/timeout, refusal, sha256 mismatch, uncompilable random plans and unparsable realised keys each given a handling? [Coverage, Edge Cases]
- [x] CHK016 Is genre handling defined for stand-ins and declared not estimable for LLM arms? [Coverage, Spec §FR-005]

## Non-Functional, Dependencies and Assumptions

- [x] CHK017 Are offline, zero provider calls, 0 USD and no credential/home path stated? [Non-Functional, Spec §FR-009, SC-003]
- [x] CHK018 Are the deviations from the entry's wording (loader path, reproduce vs snapshot, scoring outside the call, sampler) recorded as method notes? [Assumption]
- [x] CHK019 Are the MG-769 and MG-721 dependencies, the MG-811 helper reuse and the dry-run status stated? [Dependency, Divergence note]
- [x] CHK020 Are the success criteria measurable and tied to a named test? [Measurability, Spec §SC-001..004]
