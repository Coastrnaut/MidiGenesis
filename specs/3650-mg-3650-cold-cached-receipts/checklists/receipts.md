# Receipt requirements quality: MG-3650

**Purpose**: review the receipt, cache state, CPU scope, write-once and speed comparison requirements.
**Created**: 2026-12-18

`[x]` means the reviewer found the requirement quality criterion met. `/speckit-implement` reads these markers but does
not change them.

## Completeness

- [x] CHK001 Are all receipt fields named in the ledger (cache state with counts, wall, own-job CPU, workers, binary and script hashes) required? [Completeness, Spec §FR-001, Data model]
- [x] CHK002 Is it stated which runs write a receipt, including stopped runs, and what happens on a crash? [Completeness, Spec §Clarifications, Edge Cases]
- [x] CHK003 Is the receipt location stated for both the experiment runner and Morph, including Morph with no folder? [Completeness, Spec §Clarifications, Contract]

## Clarity

- [x] CHK004 Are cold, warm and mixed defined by counts, with in-run duplicates excluded? [Clarity, Spec §Clarifications, Research R2]
- [x] CHK005 Is "own job object" scope defined, along with what is recorded for any other scope? [Clarity, Spec §FR-003, Research R1]
- [x] CHK006 Is the pairing rule (two arms, equal n ≥ 3, strict alternation by start time) stated precisely? [Clarity, Spec §Clarifications, Research R4]

## Consistency and measurability

- [x] CHK007 Is the relation between the live `result.json` and the numbered copies free of conflict with AC-3? [Consistency, Spec §FR-002, Clarifications]
- [x] CHK008 Does each refusal have a named code that can be tested? [Measurability, Spec §US2, Contract]
- [x] CHK009 Is "no score or acceptance number moves" stated as a requirement with a check? [Measurability, Spec §FR-005, SC-003]

## Coverage

- [x] CHK010 Are the planted warm rerun and CPU scope error required, with dev or synthetic inputs only? [Coverage, Spec §FR-006]
- [x] CHK011 Are damaged receipts and hash differences within an arm covered? [Edge Case, Spec §US2 AS6]
- [x] CHK012 Is the Python-exception rule (brief, hashing through the C++ tool) addressed in the plan? [Constraint, Plan §Technical Context]
