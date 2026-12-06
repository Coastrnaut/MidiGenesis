# Build Requirements Quality Checklist: LLM-plan diagnostic taxonomy from stored Round 5 attempts

**Purpose**: Requirement-quality review (build domain set) for MG-739 before tasks and implement
**Created**: 2026-12-06
**Audience/depth**: autonomous feature agent and the lead at merge; merge gate; scope this feature (P2 exclusions apply)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Completeness

- [ ] CHK001 - Does every user story carry Given/When/Then scenarios, including negative cases (unregistered code, missing source, canary)? [Completeness, Spec §US1, §US2]
- [ ] CHK002 - Are the exact recorded sources the miner may read enumerated, including the two named extras? [Completeness, Spec §FR-001]
- [ ] CHK003 - Are the record fields that count as diagnostic fields specified per record kind? [Completeness, Plan §Design 2]
- [ ] CHK004 - Is the behaviour when recorded sources are absent from the checkout specified? [Completeness, Spec §Edge Cases]
- [ ] CHK005 - Are the output files and their contents (per-code table, mapping, removal rate, counts, hashes) all named? [Completeness, Spec §FR-007]

## Clarity

- [ ] CHK006 - Are "first turn", "repair turn" and "next turn removed it" defined by explicit rules? [Clarity, Spec §FR-004, §FR-005]
- [ ] CHK007 - Is "rule family" defined measurably? [Clarity, Spec §FR-006]
- [ ] CHK008 - Is the canary string defined, and is "unredacted" made testable? [Clarity, Spec §FR-009, Plan §Design 6]
- [ ] CHK009 - Is "unreadable" defined distinctly from "without diagnostics"? [Clarity, Spec §Edge Cases, Plan §Design 2]
- [ ] CHK010 - Is the removal-rate denominator stated, including the case n = 0? [Clarity, Spec §FR-005, Plan §Design 4]
- [ ] CHK011 - Are success criteria measurable (counts, byte identity, refusal rate)? [Measurability, Spec §SC-001..SC-005]

## Consistency

- [ ] CHK012 - Do the Clarifications answers agree with FR-001, FR-003, FR-008, FR-010 and FR-011? [Consistency, Spec §Clarifications]
- [ ] CHK013 - Do the spec Assumptions agree with the plan Assumptions (local evidence, P1 source, canary)? [Consistency]
- [ ] CHK014 - Is the reader consistent with the single-reader rule (no other scripts/experiments file names the evidence tree)? [Consistency, Plan §Structure Decision]

## Error and exit-code semantics

- [ ] CHK015 - Are exit codes stated (0 done, 1 check differs, 2 refused) with no new codes beyond the loader's existing classes? [Spec §FR-010, contracts/taxonomy-cli.md]
- [ ] CHK016 - Is it stated that a refusal writes no output and does not echo the canary? [Spec §US2 scenario 1, §FR-009]

## Traceability

- [ ] CHK017 - Does every acceptance scenario map to one of the two named tests and to an evidence file under `.autonomy/evidence/MG-739/`? [Traceability, Spec §US1, §US2]
- [ ] CHK018 - Are the named test names identical in spec, plan and the ledger acceptance regex? [Traceability]

## Constraints

- [ ] CHK019 - Are the Qt-free core boundary (no src/ change), offline default, `python -I` and 0 USD stated? [Constraints, Plan §Constitution Check, Spec §FR-010]
- [ ] CHK020 - Is it stated that outputs carry no message free text, MGL text, prompt or reply text and no credentials? [Constraints, Spec §FR-008]
- [ ] CHK021 - Is the observational status of the table (n per cell, no rate claim) stated? [Constraints, Spec §FR-011]
- [ ] CHK022 - Is the known limitation that cells store only the final error of an attempt documented? [Assumption, Plan §Known issues]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
