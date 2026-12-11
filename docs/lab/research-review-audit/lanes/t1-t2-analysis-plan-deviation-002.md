# RP-210 deviation 002: review fixes to the T1 and T2 analysis plan, before any report slot was filled

Exposure (first line, as 210-1 requires): the author had NOT read `t1-report.md`, rulings-2026-12-10.md, or any T1 or T2 value.

Date: 2026-12-10 (EST). Status: dated deviation note under 210-1 of deviation 001, written before any released T1 or T2
file was opened by research and before any figure of `lanes/t1-t2-reports.md` was filled. Doc-only research record.

- Applies to: `lanes/t1-t2-analysis-plan.md` at commit c37055734, git-blob sha256
  75715233d34f50b01175c146778bb9ca49fec62400c40a8fb755ca43e96eed37, as amended by
  `lanes/t1-t2-analysis-plan-deviation-001.md` at commit 848405f37, git-blob sha256
  a0b3514750753e49f898b5a2b4f3dd5f72838a73a13e232e2551671642002adf (both unchanged at the time of writing).
- Findings from: `lanes/review-closeout-shells.md` at commit bc4958751, git-blob sha256
  7c4ce6e1a1e060b584430c10399c681b97bc6b3beb9e8c30dba50c4debe358d4, §5 (T-2..T-7). T-1 and T-8 are report-shell
  fixes in `lanes/t1-t2-reports-deviation-001.md`.
- Shared rules: `lanes/exploratory-closeouts-deviation-001.md` §1 (rounding, the one class list, lead facts) applies.
- Precedence: where this note differs from the plan or deviation 001, this note governs. Because its author is not
  exposed (first line), its text changes replace the earlier text rather than sit beside it (210-1). RT-3 checks every
  rule against the plan plus deviations 001 and 002.
- Full exposure statement: the author wrote neither the plan, deviation 001, the shells nor the review. The author did
  not open `t1-report.md`, rulings-2026-12-10.md, any cells file, result.json, MidiGenesis-out, any lane log, room.log,
  any run folder or output, and opened, listed or searched no held-out path. The only run-related text seen is the
  subject lines of the last five research/paper commits; none names a T1 or T2 value. Nothing was built, run or sent; no
  token; 0 USD.

## 1. Changes

### 002-1 (T-2): no rule withdrawn or confirmed by an exposed author deciding the verdict

Replaces the "Withdraw" item of 210-1 and adds a deadline:

1. Every confirm and every withdraw is its own dated deviation (003 onward), committed before T6, whose first line is an
   exposure statement in the form of this note's first line.
2. **Confirm** fills the ruling reference; the rule text stays word for word.
3. **Withdraw**: if the author's first line says they read none of those files, the rule reads "not applied", and the report names the topic and
   lists every cell, pair or block the rule would have touched. If the author had read `t1-report.md`, the rulings file
   or any T1 or T2 value, or does not say, the withdrawal is reported beside the rule, the rule is still computed, and
   **the rule still decides the verdict sentence**.
4. A rule that is neither confirmed nor withdrawn by T6 stays as written (its "b4 default, no ruling" text applies), and
   its source cell reads "b4 default, no ruling (not confirmed before T6)". No confirm or withdraw is made after T6.

### 002-2 (T-3): the cost set of rule (c)

Added to T1-R9: "Tools USD per accepted cell" and "direct USD per accepted cell" use the complete pairs of T1.2 only:
per arm, billed USD of that arm's cells in complete pairs (all attempts) / that arm's accepted cells in complete pairs.
The 210-2 zero-accepted rule applies to these counts. Booked worst cases are never in the rule. T1.5 shows the
all-cell figure beside it (all cells that reached the model), labelled "all cells, not the rule (c) set".

### 002-3 (T-4): the seven classes in T1 and T2

Plan §5 is read through the shared class list (`lanes/exploratory-closeouts-deviation-001.md` §1.2):

| Class | T1 primary | T1 sensitivity (T1-R11) | T2 |
|---|---|---|---|
| 1 finished | outcome (`status`) | outcome | outcome; failures after tokens as T2-R6 |
| 2 operational (rerun) | not the cell; counted and listed | same | same |
| 3 not run (funds) | pair excluded, listed | refused cell counted as not accepted (plan §5 row 2 "sensitivity failed") | row missing; block incomplete (T2-R15 "key refusal") |
| 4 not run (cap) | pair excluded, listed | pair excluded, listed | row missing; block incomplete (cap or reserve 100.00, T2-R15) |
| 5 not run (time) | pair excluded, listed | pair excluded, listed | row missing; block incomplete (22:30 time stop, T2-R15) |
| 6 stopped mid-cell | pair excluded, listed (plan §5 row 5) | pair excluded, listed | row missing; block incomplete (plan §5 row 5, T2-R15) |
| 7 provider-side | pair excluded, listed (T1-R11) | refused cell counted as not accepted (T1-R11) | row missing; block incomplete (plan §5 row 3) |

Classes 3-7 are never imputed. This keeps plan §5 row 2 (class 3 enters the T1 sensitivity), so it differs from the
review's proposal to keep class 3 out of the sensitivity; the plan's row was fixed before any outcome and stays. T2's own
`budget.tokens` role refusals are class 1 outcomes (T2-R3), not class 6.

### 002-4 (T-5): the statistics of T2.3

For each cell, over the complete blocks (T2-R5):

- songs: the number of rows of that cell in complete blocks;
- mean f: the mean of f over the complete blocks in which all four f values are defined (the block set `tokens_effect`
  uses, 210-4); a block with any undefined f is left out of this column and listed;
- loop_limit hits per song (h), approved proposals per song (a), billed USD per song: the mean over the rows of complete
  blocks (h and a stay defined when f is not, 210-3);
- wall time per song: the mean, and also the median and range ("min to max"), over the rows of complete blocks;
- completed songs: rows ending rc 0 with a written .mid, by the accepted field map (T2-R13); this definition also applies
  to T2-R9's completed-songs part;
- `budget.tokens` refusals and reduced caps: counts (sums) over the rows of complete blocks.

### 002-5 (T-6): the denominator of rule (a)

Added to T1-R7: "tools cells run" means every tools-arm cell whose record attempt reached the model (classes 1, 6 and 7
with at least one dispatched request), whether or not the cell is in a complete pair. The scaled limit is that number
times 0.05, rounded down. T1.4 states the number.

### 002-6 (T-7): a mid-cell first attempt

Added after 210-8: "A class 6 first attempt stays the record; a later complete attempt is listed and never used."

### 002-7 (X-1): rounding

Every T1 and T2 decision rule is judged on unrounded values (shared §1.1 item 1): rule (b)'s lower bound against -0.10,
rule (c)'s ratio against 2, T2-R9's mean f against 0.30 and its USD ratio, and the bootstrap bounds against 0. Shown
values follow shared §1.1.

## 2. Disposition table

| Finding | Severity | Disposition | Where fixed |
|---|---|---|---|
| T-2 | major | fixed | §1 002-1: dated, exposure-stated confirm or withdraw before T6; an exposed withdrawal never changes the verdict; unconfirmed rules stay |
| T-3 | major | fixed | §1 002-2 |
| T-4 | major | fixed (modified: class 3 stays in the sensitivity, per plan §5 row 2) | §1 002-3 |
| T-5 | major | fixed | §1 002-4 |
| T-6 | minor | fixed | §1 002-5 |
| T-7 | minor | fixed | §1 002-6 |

X-1 and X-2 are disposed in `lanes/exploratory-closeouts-deviation-001.md` and applied here (002-3, 002-7).
Counts in this note: 6 findings (4 major, 2 minor); 6 fixed; 0 deferred; 0 rejected.
