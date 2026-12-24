# Classification Requirements Checklist: MG-3383

**Purpose**: Review the requirements for the common-pattern / near-copy label before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/classification.md)

`[x]` means a reviewer judged the requirement text sound; it says nothing about the implementation.

## Rule and thresholds

- [x] CHK001 Are "shared sequence", "common sequence" (held by at least 2 pieces) and "common share" defined exactly, with the 0.8 boundary inclusive or exclusive stated? [Clarity, Spec §FR-002, Clarifications] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-002 (spec.md:100) 'at least 0.8', spec.md:15-16, US2/AC3 (boundary)
- [x] CHK002 Is it stated what "held by a background piece" means (any screened line of the piece, distinct per piece)? [Gap, Spec §FR-002] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-002 (spec.md:100): any screened line, each piece once
- [x] CHK003 Is the choice of 2 pieces and 0.8 justified and recorded as a parameter that is not calibrated? [Assumption, research.md R1] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): research.md R1 gives the reasons; FR-006 (spec.md:111) and spec.md:136 say 'not calibrated'
- [x] CHK004 Are the three labels mutually exclusive and is every row given exactly one? [Consistency, Spec §FR-001, §FR-002] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-001 (spec.md:98), FR-002 (spec.md:100)

## Sources

- [x] CHK005 Are the listed sources, their order, the limit of 8 and `sources_dropped` specified consistently in the spec, data model and contract? [Consistency, Spec §FR-003, data-model.md] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-003 (spec.md:104) and data-model.md agree; the contract points to the data model
- [x] CHK006 Is it defined whether a `near_copy` or `no_hit` row also lists sources? [Gap, Spec §FR-003] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-003 (spec.md:104): every hit row lists them, a no_hit row none

## Unchanged results

- [x] CHK007 Does the spec state that hit, run_hit, max_overlap, the outcome and the row order are unchanged, and that combined mode uses the final hit flags? [Completeness, Spec §FR-004, Edge Cases] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-004 (spec.md:107) and edge spec.md:90
- [x] CHK008 Is byte identity without a background stated with the named golden, and is the weighting block's existing reason the only statement? [Clarity, Spec §FR-005] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-005 (spec.md:109) and edge spec.md:86-87

## Wording

- [x] CHK009 Is the rule text given word for word, including "declared background only" and "no legal or merit judgement"? [Clarity, Spec §FR-006, data-model.md] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-006 (spec.md:111)

## Fixtures and planted fault

- [x] CHK010 Are the blues fixture (pattern, chords, which background pieces hold it) and the expected sources precise enough to build? [Measurability, Spec §US1] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): US1 (spec.md:51-56)
- [x] CHK011 Is the distinctive-motif fixture built so that exactly the planted fault "any common sequence" labels it common while the 0.8 rule does not? [Measurability, Spec §US2] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): US2 (spec.md:70-73): 1 of 10 sequences is common, so 0.1
- [x] CHK012 Are a `no_hit` row and a hit row with share exactly at 0.8 covered? [Coverage, Spec §US2 scenario 2, §FR-002] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): US2/AC2 and AC3
- [x] CHK013 Is the case of a background piece equal to the reference covered or explicitly left as declared? [Coverage, Clarifications] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): spec.md:19-20 and :89

## Scope

- [x] CHK014 Are combined-mode spans and legal claims excluded with the split named? [Completeness, Assumptions] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): spec.md:134-137
- [x] CHK015 Is every source ask traced (AC table) and is the observable "classification" kept distinct from MG-3382's local summary? [Traceability, Spec AC table] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): table spec.md:36-41 and :134-135
- [x] CHK016 Are read-only, offline, deterministic and synthetic-only material stated? [Completeness, Spec §FR-007] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-007 (spec.md:116)

## Notes

- Boxes stay open for an independent reader; the author's review notes follow the review commit.

## Author review (2026-12-22, boxes left open for the reader)

- CHK001: FR-002 ("at least 0.8", inclusive; US2 scenario 3 at the boundary). CHK002: FR-002 (any screened line, each
  piece once). CHK003: FR-006 and Assumptions say not calibrated; research R1.
- CHK004: FR-002 gives one label per row. CHK005: FR-003, data-model.md, contract. CHK006: FR-003 (empty on no_hit).
- CHK007: FR-004 (row order added), Edge Cases (final flags). CHK008: FR-005.
- CHK009: FR-006 holds the rule text; the data model points to it.
- CHK010: US1 Independent Test (bass pattern, chords, keys, background pieces). CHK011: US2 Independent Test.
- CHK012: US2 scenarios 2 and 3. CHK013: Clarifications and Edge Cases. CHK014: Assumptions.
- CHK015: AC table; Assumptions separate it from MG-3382. CHK016: FR-007.
