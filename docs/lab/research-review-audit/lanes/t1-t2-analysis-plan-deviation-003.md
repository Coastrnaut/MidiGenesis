# RP-210 deviation 003: fixes to non-writer check 001 of the T1 and T2 plan notes, before any report slot was filled

Exposure (first line, as 210-1 requires): the author had NOT read `t1-report.md`, rulings-2026-12-10.md, or any T1 or T2 value.

Date: 2026-12-10 (EST), about 22:40. Status: dated deviation note under 210-1, written before any released T1 or T2 file
was opened by research and before any figure of `lanes/t1-t2-reports.md` was filled. It is a review fix, not a confirm
or withdraw of a rule; confirms and withdraws under 002-1 are numbered 004 onward. Doc-only research record.

- Applies to: `lanes/t1-t2-analysis-plan.md` (blob 75715233...) as amended by deviation 001 (blob a0b35147...) and by
  `lanes/t1-t2-analysis-plan-deviation-002.md` at commit 13aa29726, git-blob sha256
  840974e1eaa7c91d2a765bd478b1f6139134c492d4e55125ea98c3f9ae5b89f0 (all unchanged at the time of writing).
- Findings from: `lanes/check-shell-fixes-001.md` at commit 63619cf77, git-blob sha256
  bde6c25d6cd112546d9066f793c68d6df55cbafaf3cea531f1a44785eeec1326: m-4, and m-1 and m-8 as they apply to the plan.
- Shared rules: `lanes/exploratory-closeouts-deviation-001.md` §1 as amended by
  `lanes/exploratory-closeouts-deviation-002.md` §1.
- Precedence: where this note differs from the plan or deviations 001 and 002, this note governs. Its author is not
  exposed (first line), so its text changes replace the earlier text (210-1). RT-3 checks every rule against the plan plus
  deviations 001, 002 and 003 (and any 004 onward).
- Full exposure statement: as in `lanes/exploratory-closeouts-deviation-002.md`. The author wrote none of the plan, the
  deviations, the shells, the review or check 001. 0 USD.

## 1. Changes

### 003-1 (m-4): the T1 sensitivity counts only the cells T1-R11 names

T1-R11 reads: "Pairs with a provider-refused cell (no model output, not successfully rerun) excluded and listed;
sensitivity counts the refused cell as not accepted". The T1 sensitivity is limited to those cells:

- **Counted as not accepted in the sensitivity:** class 3 cells (the provider's zero-token spend refusal on the last
  approved key, no model output, not rerun; plan §5 row 2 "sensitivity failed"), and class 7 cells that the provider
  refused before any answer (no model output).
- **Not in the sensitivity:** class 7 cells whose answer came from a model other than the pinned one (provenance
  mismatch). They had model output, so T1-R11 does not name them. Their pair is excluded in both the primary and the
  sensitivity analysis and is reported on its own line in T1.5: "wrong-model (provenance) cells: k; pairs excluded:
  <pair ids>", with each cell in the entry form of T-8. If there are none, the line reads "wrong-model (provenance)
  cells: 0".
- Classes 4, 5 and 6 stay out of the sensitivity, excluded and listed, as in 002-3.

The class 7 row of 002-3's table is replaced by two rows:

| Class | T1 primary | T1 sensitivity (T1-R11) | T2 |
|---|---|---|---|
| 7 provider-side: refused before any answer | pair excluded, listed (T1-R11) | refused cell counted as not accepted (T1-R11) | row missing; block incomplete (plan §5 row 3) |
| 7 provider-side: provenance mismatch | pair excluded, listed on its own line | pair excluded, listed on its own line | row missing; block incomplete (plan §5 row 3) |

### 003-2 (m-1): "reached the model" in rules (a) and (c)

- 002-5 is replaced by: "tools cells run" (T1-R7) means every tools-arm cell that reached the model in the one shared
  meaning (shared rule §1.6: input plus output tokens above 0, summed over every request of every attempt of the cell),
  whether or not the cell is in a complete pair. The scaled limit is that number times 0.05, rounded down. T1.4 states
  the number. This set is never larger than the 002-5 set, so the scaled limit can only be lower or equal.
- In 002-2, the all-cell figure shown beside rule (c) ("all cells that reached the model") uses the same meaning. Rule
  (c) itself stays on the complete-pair set.

### 003-3 (m-8): the deadline of 002-1 and of the header

In 002-1, "committed before T6" becomes "committed before Fri 2026-12-11 06:00 EST or the T6 event, whichever comes
first" (shared rule §1.8, step 4). A confirm or withdraw committed after that point is not applied: the rule stays as
written and reads "b4 default, no ruling (not confirmed before T6)". The T-1 header lines are due by the same deadline
(step 5).

## 2. Disposition table

| Finding | Severity | Disposition | Where fixed |
|---|---|---|---|
| m-4 | minor | fixed (sensitivity limited to the cells T1-R11 names: class 3 and class 7 refused before any answer; provenance-mismatch class 7 reported separately) | §1 003-1 |
| m-1 | minor | applied (fixed in `lanes/exploratory-closeouts-deviation-002.md` §1.6) | §1 003-2 |
| m-8 | minor | applied (fixed in the shared note §1.8) | §1 003-3 |

Counts in this note: 1 finding fixed here (minor); 2 applied from the shared note; 0 deferred; 0 rejected.
