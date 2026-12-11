# Status: RP-199 Q11 window outcome

**Date**: 2026-12-10 | **State**: research deliverables written; four items blocked on others; nothing committed by this agent.

## Frozen files (`docs/lab/research-review-audit/agents-1210b/q9-q11/`)

| File | sha256 |
|---|---|
| q11-rule.md | 619e8ea04ce76bb9392a9888ffbf3ad3b3f59b48a22fbdf3ff51ec85587fe615 |
| q11-cases.md | 7124ccb39ed8ff12b93f6aa72182d35f39e9afeccc6022733737159e199b8584 |
| q11-variant-record.md | template (state open) |

## Quickstart results

1. Three files present: yes.
2. Re-hash matches the table: yes.
3. `grep -c "^## " q11-rule.md` = 10.
4. Named negatives:
   - missing result: N01, N13, N14, N22;
   - truncated accepted answer: N02-N06, N11, N12, N21;
   - offline material: N08, N09.
5. Scripted check: 22 negatives all Q11 (A) = 0; 10 positives all Q11 (A) = 1; 0 mismatches.
6. TBD/TODO count 0 in all three files.
7. Checklists: requirements 0 unchecked (16/16); review 0 unchecked (20/20).

## Decisions to note (reversible, research lead)

- The variant follows design v6.5 §6 [v6.2: N1] mechanically (B iff the F0 exit receipt is not PASS). b108 Q11-2's
  "owner's dated words" branch is superseded. The record keeps an optional owner-acknowledgement field.
- Song-level missing evidence after initiation fails the song. b87/r19-07 called it "not estimable"; v6.5 rules out a
  per-song mix.
- Cause classes model / instrument / ambiguous as in RP-198, plus **halt** for `not_attempted` windows after a §11
  stop not tied to a window. A halt counts for the no-go only as a driver fault.

## Blocked

- T010: MG-1134 `q11-wire-linkage-report.json` on the candidate build (row-by-row match).
- T011: rule hash placed in the design before H1 (RP-190 design writer).
- T012: RT PASS by a non-writer naming both hashes.
- T013: variant record filled at H2 from the F0 exit receipt.
