# XC-27: final read of the technical report (2026-12-12)

**Verdict: ready to sign off once the 3 major corrections are applied.** 0 blockers, 3 majors, 9 minors. No wrong result,
p value, grade or cost was found. The manuscript has two stale points of its own, listed apart.

Read: `docs/lab/paper/technical-report.md`, all 3,134 lines, on `research/read2`. Line numbers are from that version.
Corrections: [xc27-report-patches.tsv](xc27-report-patches.tsv), 21 rows (15 for the report, 6 for the manuscript). Each
exact text was found exactly once, both here and on `research/paper` at 0f4d978c6. The report itself was not edited.

## Blockers

None.

## Major

| # | Line | Finding | Source |
|---|---|---|---|
| 1 | 7-10 | The opening says the owner's blind session is still planned. No session was held, and none is planned before the 400 USD study | Manuscript Section 6.4, Slot L; rulings 201 |
| 2 | 2249-2251 | "Every RC1 result was traced to its source commit, program, command and settings" says too much. The trace is met for the 35 offline entries and only partly met for the paid lines. "All 35 offline entries with a result" is also wrong: 25 have a result and 10 are not estimable | `record-trace.md`, verdict and sections 2 and 5; report line 1484 |
| 3 | 1846 | "Theme recurrence reads 0 for MGL songs" contradicts line 511, which says it is unknown (not measured) | Report line 511; manuscript Section 3.7 |

## Minor

| # | Line | Finding | Source |
|---|---|---|---|
| 1 | 1523, 1526 | Table T16, column Items: E44 lacks item 71 and E48 lacks item 23 | `deviations.md` on main, items 23 and 71; manuscript Table 11 |
| 2 | 1486-1487 | Semicolon breaks the sentence about the null and contrary results | - |
| 3 | 26-29, 1793 | The reading guide and the head of Section 9 leave out that Section 9.2a is about RC1. "Filled after the runs" is a leftover | Section 9.2a |
| 4 | 645 | "Three of those five" names four rows of Table T2 (item 26, item 27 twice, item 28) | Table T2 |
| 5 | 660 | "A product entry point is pending", although a later row of the same table adds it (c6c4fc05) | Table T2, line 668 |
| 6 | 709-710 | The list of places that cite later deviations is out of date (Table T16, item 70) | Table T16; Section 11 |
| 7 | 34-49 | MDE, ITT, PP, AUC, ICC and XC-NN are used in Sections 6 and 7 but not defined | Manuscript Section 5.8 for ITT and PP |
| 8 | 2253-2254 | The reproduction order is packed into one long bracket and has to be read twice | Deviation item 70; rulings 185 |
| 9 | 111-113 | "Unmeasured" follows a sentence that names one comparison, made without a significance test. "Stays open" fits | Same paragraph |

## Manuscript statements that disagree with the report

These faults are in `manuscript.md`. Skip the rows if the manuscript's own reader has already handled them.

1. Lines 9, 1818 and 1999 still describe the owner's listening session as planned. Slot L (line 1492) says none was held.
2. Lines 114, 136 and 1000-1001 say the paid comparisons or Slots G, I and K are empty. They are filled (lines 1202,
   1605 and 1436).

## What was checked and agrees

- **Counts:** constructs, census, audit groups, review waves, X5 and X8 tables, and 42 = 25 + 10 + 7 in Section 7.
- **Statistics:** every Holm value of Table 7.2a was recomputed. So were the raw p values of E05, E06, E08 and the
  McNemar test of X2.
- **Grades:** Section 7.2 follows `v2/decision-rules.md`. The weakened reasons match the four contrary entries (rules W-2
  and L-2). Null entries rightly weaken nothing outside their own family (rule L-1).
- **Table T16:** all 42 rows match `experiments.md` Section 5.3 for folder, hash prefix and status.
- **References:** every manuscript section, table and limitation number cited resolves. The highest ruling cited is 194.
- **Claim strength:** no score is presented as musical quality. Supplement blocks are described without a test.
- **Status:** nothing says a reproduction has run. E43 and E63 are given as not run, `holdout_sealed`.
- **Rights (REV-15):** no copied passage and no artist imitation was seen. Quotations are short and attributed.

## Open

- **Reproduction status:** rulings 204 says the Linux step was about to start at about 15:36 EST. "No step has run yet" must
  be checked again on the day of sign-off.
- **Newer text:** `research/paper` has since rewritten the phrase development and leap recovery note (line 1074). Its
  percentages agree with the counts given there. Its source, `engineering/metrics-studies/validity-study.md`, was outside
  this read.

## Not checked

- Code line references, web links and DOIs.
- `experiments.md` outside Section 5.3, and the cited papers themselves.
- Bootstrap intervals, and raw p values other than those named above.
- Manuscript Section 4, which was searched but not read in full.
