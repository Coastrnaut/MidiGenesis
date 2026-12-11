# Q11 variant record (RP-199; b108 Q11-2)

**State**: open (template; filled at H2 from the F0 exit receipt for sub-check 11)
**Rule** (design v6.5 §6 [v6.2: N1], fixed in H1): variant A (Q = Q1..Q11, every cell) iff the F0 exit receipt for
Q11's wire schema is PASS; otherwise variant B (Q = Q1..Q10, Q11 descriptive, every cell). Never a per-song or
per-arm mix. Q11 rule: `q11-rule.md` (sha256 in `specs/rp-199-q11-window-outcome-uniform/status.md`).

## Branch A (receipt PASS)

- Variant: A, uniform Q1..Q11 for every cell.
- F0 exit receipt: `q11-wire-linkage-report.json`, sha256: ______, candidate build: ______.
- RT verdict (non-writer) on the A check: ______, date and time (EST): ______.

## Branch B (receipt not PASS)

- Variant: B, Q = Q1..Q10 for every cell; Q11 computed by `q11-rule.md` and reported per arm as descriptive.
- F0 exit receipt: sha256 ______ or "absent"; reason it is not PASS: ______.
- Q10 B-only clause in force: an answer counts as accepted for Q10 only if its linked wire request is intact
  (`q11-rule.md` §6).
- Owner acknowledgement (optional, does not choose the variant): words ______, date and time (EST): ______.

## Common fields

- H2 date and time (EST) the outcome was recorded: ______ (before the first pilot send).
- **Exposure**: which arm data, if any, existed when this record was written: ______ (must be "none").
- Cells covered: all cells of the registered design (count ______).

## Refusal conditions (the registration checklist refuses the record or the protocol if any holds)

1. Q is computed over ten checks for some songs and eleven for others (planted case V01).
2. The variant differs by arm, cell or song (V02).
3. The record is dated after the first arm send, or changed after arm data (V03).
4. The variant does not follow the receipt state (V04).
5. The exposure field is anything other than "none".
