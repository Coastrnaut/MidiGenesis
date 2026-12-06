# Research-only Requirements Quality Checklist: Holdout unseal and verification

**Purpose**: Requirements-quality gate (domain set: research-only) for MG-776 before tasks and implement
**Created**: 2026-12-05
**Audience**: autonomous feature agent and the lead at merge; depth: merge gate; scope: this feature

Note: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean implementation is done.

## Completeness

- [x] CHK001 Does every user story carry Given/When/Then scenarios including the negative cases (hash mismatch, missing file, invalid song, unseal before the freeze, non-descending commit)? [Completeness, Spec §User Scenarios]
- [x] CHK002 Is the state before MG-769 (still sealed) specified so the tests have a defined expectation now? [Completeness, Spec §US2/AC4]
- [x] CHK003 Is the content of the unseal record fully listed? [Completeness, Spec §FR-005]

## Clarity

- [x] CHK004 Is "the unseal commit" defined unambiguously? [Clarity, Plan §Assumptions]
- [x] CHK005 Is the MGL check named as an existing shipped command, with its pass/fail rule? [Clarity, Spec §FR-004]
- [x] CHK006 Are the outcome words and exit codes defined (R6-061, verdicts in `outcome`)? [Clarity, Spec §FR-007, Contract]

## Existence

- [x] CHK007 Does every named command, file, ctest and diagnostic exist or get created by this feature (corpus.py holdout group, unseal.json, both governance tests, outcome words)? [Existence, Plan §Files]
- [x] CHK008 Is the synthetic stand-in's location stated and kept out of the real sealed folder? [Existence, Plan §Data and fixtures]

## Traceability

- [x] CHK009 Does each acceptance scenario map to one of the two named tests? [Traceability, Spec §Independent Test]
- [x] CHK010 Is the pass evidence file named (.autonomy/evidence/MG-776/holdout-unseal.json) with the divergence note? [Traceability, Spec §Divergence note]
- [x] CHK011 Is the rule that no product or instrument feature depends on MG-776 traceable to the ledger records it checks? [Traceability, Spec §FR-006]

## Boundaries

- [x] CHK012 Is it stated that the change is limited to scripts, tests and the MG-649 check exemption (no product change, no C++)? [Scope, Spec §FR-008, Plan §Files]
- [x] CHK013 Is it stated that no code of this feature reads the real sealed folder before MG-769 and that the source has no default? [Constraints, Spec §Edge Cases, FR-001]
- [x] CHK014 Are offline, 0 USD and privacy (no file content in the record) requirements stated? [Constraints, Spec §FR-005, FR-008]
