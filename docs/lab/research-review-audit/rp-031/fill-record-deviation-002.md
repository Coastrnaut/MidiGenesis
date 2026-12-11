# RP-031 fill record, note 002: fixes to non-writer check 001, before any slot was filled

Date: 2026-12-10 (EST), about 22:40, written before any slot of `docs/lab/paper/v2/rp031-report.md` was filled and
before T6. Doc-only research record.

- Applies to: `rp-031/fill-record-deviation-001.md` at commit 13aa29726, git-blob sha256
  ef97b6cd81d92e6be491c1d3ed1f6d34cf51d6f31c937bcc59ad026ee49b2cd1 (unchanged at the time of writing), and through it to
  `rp-031/fill-record.md` (blob 93d51c12...) and the skeleton (blob 3f1b638f...), as pinned in note 001.
- Findings from: `lanes/check-shell-fixes-001.md` at commit 63619cf77, git-blob sha256
  bde6c25d6cd112546d9066f793c68d6df55cbafaf3cea531f1a44785eeec1326: m-2, m-5, m-7, and m-1 and m-8 as they apply here.
- Shared rules: note 001 §1 as amended by `lanes/exploratory-closeouts-deviation-002.md` §1 (settings of a segment,
  "reached the model", class 2, waiting steps).
- Precedence: where this note and note 001 differ, this note governs. No registered text or registered report section is
  changed; the registered ITT rule stays.
- Exposure statement: as in `lanes/exploratory-closeouts-deviation-002.md`. 0 USD.

## 1. Fixes

### m-2: the T2 column of class 7 and of class 6 cells that are not uncertain

T2's outcome columns are "realises (all 5 seeds)", "failed (model outcome)", "uncertain" and "not started". Class 7
cells (provider refusal before any answer, or a provenance mismatch) and class 6 cells that are not uncertain (stopped
after dispatch by a spend refusal, a cap or a budget code) are counted in **no** T2 outcome column: never as failed,
uncertain or not started. They appear in T2b only. T2's "cells" column still counts every planned cell. The registered
ITT value of these cells (0) is unchanged.

The T2b caption (note 001 R-2) gets one more sentence at the skeleton edit (waiting step 1), placed after "PP rows drop
them.":

```
T2b's "stopped mid-cell" column counts every class 6 cell; those that are not uncertain are that column minus T2's "uncertain" column. Class 6 cells that are not uncertain and all class 7 cells are in no T2 outcome column. Per arm: cells = realises + failed (model outcome) + uncertain + not started + (stopped mid-cell - uncertain) + provider-side.
```

The sentence holds no empty table cell, so the expected recount stays 324. If that sum does not hold for an arm, the
review sheet writes "unreconciled, under review" for that arm, never 0.

### m-5: tokens over every attempt, record attempt shown apart

The R-4 rows are replaced as follows:

| Column | Field and set |
|---|---|
| input tokens, output tokens | per-request usage counts in the wire log, summed over every request of every attempt of the cell |
| cache tokens | cache read and cache write tokens, each summed over every request of every attempt of the cell; shown "read / write", each with its own median |
| calls | every dispatched request of every attempt of the cell, including retries and repair turns |
| cells (T1, §7) | cells that reached the model (shared rule §1.6: input plus output tokens above 0 over all attempts); other cells are counted in their class and are not in the cost medians |

Charged USD stays "every request of every attempt" (note 001). Repairs and wall time stay the record attempt. For every
cell with more than one attempt, the trace row also shows the record attempt's own input, output and cache tokens and
calls, in the value cell after the all-attempt value, written "record attempt: <values>". The report's columns show only
the all-attempt values.

### m-7: R-8 wording

The R-8 text of note 001 is read as: "Rejected; there is no conflict. The spec sets a minimum ("at least every number in
T3, T4 and §7 and a sample of 10 other cells"); the fill record's fixed rule (every third filled T7 cell from P001, about
100 cells) meets it and is chosen before any value. No spec edit is needed; the fill record's rule is the sample." This
matches note 001's table entry "rejected (no conflict)". The disposition is unchanged.

### m-1 and m-8 applied

- m-1: the "cells" row above uses the one meaning of "reached the model" (shared rule §1.6). R-4's earlier wording
  "dispatched at least one request (classes 1, 6 and 7)" is withdrawn.
- m-8: waiting steps 1 (skeleton edit, now including the T2b sentence above) and 2 (R-4 field-name line, now also naming
  the field of the record attempt's token counts) are due by Fri 2026-12-11 06:00 EST or T6, whichever comes first
  (shared rule §1.8), with the fallbacks given there.

## 2. Disposition table

| Finding | Severity | Disposition | Where fixed |
|---|---|---|---|
| m-2 | minor | fixed | §1 m-2: class 7 and non-uncertain class 6 in no T2 column, T2b only; T2b caption sentence with the balance |
| m-5 | minor | fixed | §1 m-5: tokens, cache tokens and calls over every attempt; record attempt shown apart in the trace row |
| m-7 | minor | fixed (wording only; R-8 stays rejected, no conflict) | §1 m-7 |
| m-1 | minor | applied (fixed in `lanes/exploratory-closeouts-deviation-002.md` §1.6) | §1 R-4 "cells" row |
| m-8 | minor | applied (fixed in `lanes/exploratory-closeouts-deviation-002.md` §1.8) | steps 1 and 2 |

Counts in this note: 3 findings fixed here (all minor); 2 applied from the shared note; 0 deferred; 0 rejected.
