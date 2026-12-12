# Non-writer review of the RC1 tables: mismatches and overclaims only (2026-12-12)

Reviewed at c1d76e98c, by an agent that did not write the tables. Every checked number is in
`nonwriter-review-2026-12-12.tsv`; the numbers were recomputed from the stored outputs before any comparison, and
`xc13_tables.py` was not opened. Line numbers are those of c1d76e98c. The text on E04, the count of newly backed
reasons and E08 is being rewritten under rulings §184, so only its numbers were checked.

**Result:** `rp031-report-v2.md`: 941 of 941 cells match. Manuscript 6.2 (and Slots A, B and J) and technical report
7 to 7.2: all match except the items below. Table 11 rows 55-69: all agree with the deviations text.

## Mismatches

1. **E44, number of recorded calls.** The run's log has 481 calls (`attempts.jsonl`, the recorded index and the manifest
   agree). 491 is the sequence number of the last
   call: ten check and analysis lines come before it. Deviation item 49 and rulings §79 also say 491; a frozen item is corrected by an addendum, not edited.
   - Manuscript line 1172: replace "after all 491 recorded calls had finished" with "after all 481 recorded calls had finished".
   - Technical report line 1517: replace "after 491 recorded calls" with "after 481 recorded calls".
2. **E35, unit.** 96 is the number of tools, not of cells: 96 of 97 audited tools, 26,400 inputs on the two paths.
   - Manuscript line 1179: replace "On the paths that were tested (96 cells) no invalid input was accepted" with
     "For the other 96 of 97 tools (26,400 inputs on the two paths) no invalid input was accepted".
   - Technical report line 1511: replace "0 false accepts in the 96 cells tested" with "0 false accepts for the other 96 of 97
     tools (26,400 inputs)", and in the Units column "96 cells" with "96 of 97 tools".
3. **E64, format loss.** The format-loss list has 29 metrics, but 3 are also among the 39 (`development.thematic_return_timing`,
   `expressive.velocity_contour_correlation`, `form.phrase_length_entropy`).
   - Manuscript line 1061: replace "29 further metrics are listed apart as format loss" with "29 metrics, 3 of them among the
     39, also changed through format loss".
   - Technical report line 1531: replace "29 listed apart as format loss" with the same words.
4. **Results commit.** a25c2e1b9 was replaced before the push (rulings §183).
   - Manuscript line 1587: replace item (k) with "(k) The closing outputs of the private results repository are in commit
     685c6d3fe, and the last operator-log lines in 2dcf0545b."
5. **Spend gaps, mixed bases.** Two of the four figures are not "below the wire total".
   - Manuscript lines 1585-1586: replace item (j) with "(j) For keys 2 to 5 the spend ledger is below the wire total by
     11.906370, 2.232813, 1.962229 and 4.608128 USD. Of these, 0.439325 USD (key 3) and 0.118805 USD (key 4) were booked
     but not billed; the rest is unexplained. Key 1 differs by 0.000454 USD. The wire total is the record."
6. **Items column, technical report Table T16.** Line 1484 says that a dash means no deviation item names the entry.
   Items 26 and 52 name E06, and items 52, 54 and 66 name E43 and E63.
   - Lines 1496, 1516 and 1530: replace the dash under "Items" with "26, 52" (E06) and "52, 54, 66" (E43, E63). Or change
     line 1484 to "means that no deviation item changes the entry's result".
7. **E52, robustness input.** E39's result file gives "not representable" for E52.
   - Technical report line 1701: replace "no label (not run)" with "no label (not representable)".

## Overclaims

1. **E50, by omission (rulings §181).** The text says that E50 met its criterion. It does not say that the registered falsifier is
   met as well, or how few codes changed.
   - Manuscript line 1111, Criterion cell: replace "met, close to the limit; the interval starts at 0, and E39 labels the sign mixed" with
     "support rule met, close to the limit; **the registered falsifier is met too**, because the interval includes 0. Only 3 of
     83 codes changed (`mgl.arr.unknown_instrument`, `mgl.sem.unknown_engine`, `mgl.sem.unknown_reference`). Fix over hint:
     0.013 [0.0, 0.063], p 0.15. E39 labels the sign mixed".
   - Manuscript line 1085: after "E47 and E50." add "E50 also met its registered falsifier, so it shows only that a hint naming the
     nearest valid name repaired three kinds of unknown-name error for a mechanical repairer."
   - Technical report line 1522: after "raw p 0.0416" add "; the registered falsifier is met too (the interval includes 0); 3 of 83
     codes changed".
2. **E41, coverage.** "1,000 generated cases per relation and class" holds for the metrics only. Each of the seven failing engine
   components was tested on 2 cases, and for the least covered metric pair the detectable violation rate is 0.27, not the nominal 0.003.
   - Manuscript line 1056: replace "1,000 generated cases per relation and class" with "1,000 generated cases per relation for the
     metrics, fewer where a relation did not apply (detectable rate up to 0.27); the seven engine failures rest on 2 cases each".
   - Technical report line 1514, Units cell: replace "1,000 cases per relation and class" with "1,000 cases per relation for metrics; 2
     cases for each failing engine component".

No other sentence goes beyond its entry's registered paper consequence, "exploratory" is present where it is required, and every
not-run reason matches the deviations text (items 66-69 read on `closeout/records`).

## Small wording point

- `rp031-report-v2.md` section 4: "Empty until the runs end." is out of date. Replace it with "Filled from the stored outputs on 2026-12-12."

## Not checked, and one exposure

- The manuscript's U and L blanks (line 1029) and Slots G, I, K and L are not filled, so there was nothing to check.
- The agreement of the Holm values with the frozen claim table stays open, because that table does not exist yet. The printed values match an own
  step-down computation over the 17 raw p values.
- The 46-file custody check and the 184 + 40 provenance rows were compared with their logs, not repeated.
- The per-key ledger balances come from the closing records. The wire totals were summed again from the logs.
- While listing file structure, the reviewer printed the metric values of one route song (stage 1, arm C, P001) and the outcome fields
  of one arm A cell (P001). They were not recorded or used, and no adherence value was seen.
