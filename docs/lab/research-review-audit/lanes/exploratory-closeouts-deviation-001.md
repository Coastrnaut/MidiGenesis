# RP-207 closeout shells, note 001: fixes to the non-writer review, before any slot was filled

Date: 2026-12-10 (EST), written before any slot of any shell was filled. Doc-only research record.

- Applies to: `lanes/exploratory-closeouts.md` at commit 9aeddb55b, git-blob sha256
  20a18cc9cb68267c1b2664a47fd16fa2faab9816403c5ca4bb0b16598b54950d (unchanged at the time of writing).
- Findings from: `lanes/review-closeout-shells.md` at commit bc4958751, git-blob sha256
  7c4ce6e1a1e060b584430c10399c681b97bc6b3beb9e8c30dba50c4debe358d4: X-1..X-5 (all shells) and L-1..L-8 (closeouts).
- Precedence: where this note and the shells file differ, this note governs. The shells file is not edited by this note;
  the filler applies the rules below while filling. The spec `specs/rp-207-exploratory-lane-closeout-reports/` is read as
  narrowed by this note (every narrowing below keeps FR-004 and SC-004: the O + P2 row stays the only pooled figure).
- Exposure statement: the author wrote none of the shells and none of the review. The author did not open
  rulings-2026-12-10.md, any cells file, result.json, MidiGenesis-out, any lane log, room.log, any run folder or output,
  or `t1-report.md`, and opened, listed or searched no held-out path. The only run-related text the author saw is the
  subject lines of the last five research/paper commits (in `git log`), one of which names a P1 not-run count; no T1, T2,
  RC1 or closeout value was seen. Nothing was built, run or sent; no token; 0 USD.

## 1. Shared rules for all five shells (X-1, X-2, X-4, X-5)

This section is the one home of the shared rules. The notes for RP-031 (`rp-031/fill-record-deviation-001.md`), the P1
field list (`lanes/p1-scale-reference-fields-deviation-001.md`) and T1/T2 (`lanes/t1-t2-reports-deviation-001.md`,
`lanes/t1-t2-analysis-plan-deviation-002.md`) cite it and do not restate it in other words.

### 1.1 Rounding (X-1)

1. **Decisions use unrounded values.** Every decision rule and threshold (T1 rules (a)-(c), T2-R9 and T2-R10, the
   RP-031 Holm step against 0.05, any "k of n" bound) is judged on the full value the tool prints or the hand
   calculation gives, before any rounding. The trace row keeps that full value.
2. **Shown values:**

| Kind of value | Shown as |
|---|---|
| proportions, shares, adherence, differences, f, h and a means, interval and bootstrap bounds, HL shift, SD | 3 decimals |
| p values (raw and Holm-adjusted) | 4 decimals; "< 0.0001" when below 0.0001 |
| achieved MDE (d) | 2 decimals |
| USD totals, caps and line or lane spend | 2 decimals |
| USD per cell, per row, per song or per accepted cell (mean, median, max, range) | 4 decimals |
| S, C, W and study spend | copied at the 6 decimals the driver logs |
| token, call, row, cell, attempt and song counts | whole numbers (a median of an even count of whole numbers may end in .5) |
| W statistic of the Wilcoxon test | as printed (whole or .5) |
| wall time | whole seconds |
| clock times | EST, to the minute |

3. **Rounding is half away from zero** (2.0005 to 3 decimals is 2.001; -2.0005 is -2.001). A tool whose own rounding
   differs is not used for the shown value; the shown value is rounded by this rule from the full value.
4. **A value that rounds onto a threshold** is shown with as many more decimals as needed (up to 6) to show which side
   of the threshold it is on, and its verdict is the unrounded verdict.
5. **Medians:** the median of an even count is the mean of the two middle values of the sorted list; a range is
   written "min to max". No interval for a median is reported in any shell.

### 1.2 The one class list (X-2)

Every attempt falls in exactly one class. Every planned cell (row, song) falls in exactly one class, the class of its
record attempt; the record attempt is the first attempt that produced model output, or, if none did, the last attempt.

| Class | Name written in reports | Definition (plain words) |
|---|---|---|
| 1 | finished | the attempt produced model output and ended: rc 0, or rc 3 with a model failure code (a model outcome) |
| 2 | operational (rerun) | the attempt dispatched nothing or got only a zero-token spend refusal, and the same cell was rerun on the lane's next approved key or after the stated fix; the rerun is the cell. Class 2 is an attempt class only: it is never a cell's final class |
| 3 | not run (funds) | zero-token spend refusal on the lane's last approved key; not rerun |
| 4 | not run (cap) | refused before dispatch by a cap, a room or share check, the C formula, a key-room floor, a reserve limit or a written ruling; the copied b134 words "not run (budget)" mean this class |
| 5 | not run (time) | not started because the Sat 2026-12-12 23:59 EST hard stop or a lane's own time stop came first, including a quiet-window pause that ran past the stop |
| 6 | stopped mid-cell | stopped after the first dispatch by a spend refusal, a cap or budget code, or left uncertain (dispatched with no result); never resent |
| 7 | provider-side | the provider refused before any answer, or the answer came from a model other than the pinned one (RP-031 C2 provenance mismatch); not rerun |

- Classes 3-7 are never imputed, never replaced and never pooled with class 1. Each report treats them as its own
  registered analysis says: RP-031 in `rp-031/fill-record-deviation-001.md` §2; T1 and T2 in
  `lanes/t1-t2-analysis-plan-deviation-002.md` 002-3; closeouts and P1: counts only.
- A study's own role-level refusals that are outcomes by its rules (T2's `budget.tokens` role refusals, T2-R3) are
  class 1, not class 6.
- A checkpoint replay of an earlier attempt's output (RP-031 stage 1 into stage 2 folders) is not a new attempt.

### 1.3 Lead facts (X-4)

A value that comes from the lead counts only when it cites one of:

1. a lead log or record by path and line number, together with the commit that holds the file or the file's sha256
   as the lead gives it; or
2. the lead's message copied word for word, with its time EST, into the "Facts received log" of the shells file or into
   `specs/rp-207-exploratory-lane-closeout-reports/handoff.md`, and committed before the value is used; the citation
   then names that commit.

"message time EST" alone is not a citation. A value without one of the two is written "unknown (lead: no checkable
citation)".

### 1.4 Counting in words (X-5)

Each count is described in plain words first. The commands in the shells files are optional checks only.

- RP-031 empty slots: in `docs/lab/paper/v2/rp031-report.md`, look at every line that starts with `|`. Skip separator
  lines (cells made only of dashes and colons) and the column-definition tables. In every other line, count the cells
  that are empty or hold only spaces. Add the counts table by table. On blob 3f1b638f... this gives 16, 11, 69, 56, 36,
  25, 45, 4, 4, 10 and 12, total 288 (re-checked 2026-12-10 by the author with a plain string split, no pattern).
- Closeout placeholders: in each `##` section of `lanes/exploratory-closeouts.md`, count the `{` characters. On blob
  20a18cc9... this gives 48, 25, 10, 9 and 16 for sections 1, 2, 4, 5 and 6, and 0 for the other sections except the
  part before the first `##` heading, which holds 4 `{` characters, all inside the optional command itself (the shells
  file says 3 because its command counts brace pairs; the section counts agree).

## 2. Closeout fixes

### X-3 (closeouts part): the label travels with every table and sentence

- Each filled field table gets a caption line directly above it: "<lane or line id>, exploratory, not evidence".
- Each allowed sentence, when filled, starts with "Exploratory, not evidence: ". Example: "Exploratory, not evidence:
  RR-2 ran 30 cells on key 3 from ... ".
- The captions and prefixes hold no `{`, so the placeholder counts (SC-001) do not change.

### L-1: one list of allowed pooled figures

The closeouts file allows exactly one pooled figure, as spec FR-004 and SC-004 say:

| Allowed pooled figure | Rows | Statistic | Source |
|---|---|---|---|
| O + P2 sensitivity row (L-2) | all rows sent in lane O and in lane P2, per arm (O, O-min) | counts and USD only, written "k of n" | the lead's O and P2 facts |

The following are **one line, not a pooled figure**, because the spec's own clarification reports a segmented line as
one line: RR-1a + RR-1b as the RR-1 line; T1b segments of one line (L2 seg1-seg3 and any other segmented L line); a
frozen-ring line that ran on key 3 and then key 5 (L-7). A line-level mean or maximum over its segments is allowed only
when the segments share every setting. The P1 inventory sum over P1-a and P1-b (counts and USD only, never a rate,
mean, median or maximum across the segments, because they differ in max_tokens) is governed by the P1 note.

Not in the closeouts (removed from the copied b134 sentences): the pooled T1 + RR-1 estimate (seeds 2, 3, 31, 32), the
RR + P3 pooled sensitivity row, and any rate pooled over segments or lines. SC-004 is checked as "0 pooled figures
outside the table above".

### L-2: the O + P2 row

- Content: per arm (O, O-min): rows sent; rc 0 rows; rc 3 rows per failure_code class; rows in each of classes 3-7;
  billed USD and booked USD. Each count is written "k of n rows sent". No rate, no percentage, no test.
- Caption: "O + P2 pooled sensitivity row, exploratory, not evidence".
- Build check: when filling lane O and lane P2, the filler adds one field row to each table, without any `{`:
  "Build label and binary sha256; key (note 001 L-2)", filled from a lead fact under §1.3.
- The row is computed only when both lanes' binary sha256 values are equal and both used the same key. Otherwise the
  row reads "not computed (different build or key)" with both values shown.

### L-3: results the closeouts do not carry

The closeouts carry none of the following, and the matching b134 allowed sentences are not used: the RR-1 estimate,
the pooled T1 + RR-1 estimate and the "T1 replicated / not replicated" verdict; the T1b verdict sentences; RR-2..RR-5
arm samples as sensitivity rows; the RR + P3 pooled row; O vs O-min within O or within P2; an rc 3 rate for O or P2.

In their place, each section gets one line: "Results of this lane's registered analysis: <path> at <commit>, git-blob
sha256 <value>." The research lead names that file before T6 (waiting step). If none is named before T6, the line reads
"no analysis file named before T6" and RP-207 reports no result for that lane. An rc 3 figure that the closeouts do
carry is a count, "k of n rows sent, per arm" (L-4).

### L-4: denominators

- Mean billed USD per cell = billed USD total of the line (all attempts) / number of cells that reached the model
  (input plus output tokens above 0, counted once per cell). For O and P2 a row is a cell.
- Max per cell = the largest billed USD of one cell, summed over all its attempts.
- An rc 3 figure is "k of n rows sent, per arm", never pooled across arms; never written as a rate or percentage.

### L-5: the counting unit

All counts in the field tables are cells (rows). Attempts get their own field row in each table, without any `{`:
"Attempts; attempt-2 reruns; key of each attempt (note 001 L-5)". A cell rerun as attempt 2 is counted once, in its
final class (§1.2). Billed and booked spend include every attempt.

### L-6: balance check

Each filled instance ends with one line before its wording check:
"Balance: planned n = finished + not run (funds) + not run (cap) + not run (time) + stopped mid-cell + provider-side"
with the numbers (classes 1, 3, 4, 5, 6, 7; class 2 attempts are shown on the attempts row, not in the balance). If the
two sides differ, the gap is written "unreconciled, under review", never 0.

### L-7: a line across the key-3 release

Reported as one line. The attempts row (L-5) gives the key of each cell. No figure is pooled across lines on different
keys or builds.

### L-8: the missing section 3

Section 3 of the closeouts reads: "3. P1 is not a closeout; see `lanes/p1-scale-reference-fields.md` (fixed at
9aeddb55b) and `lanes/p1-scale-reference-fields-deviation-001.md`." The filler adds this line above section 4 at the
first fill; it holds no `{`.

## 3. Disposition table

| Finding | Severity | Disposition | Where fixed |
|---|---|---|---|
| X-1 | major | fixed | §1.1: one rounding rule, decisions on unrounded values, half away from zero, no median interval |
| X-2 | major | fixed (refined) | §1.2: seven classes; class 2 is an attempt class only, class 4 includes reserve limits and rulings, class 6 includes uncertain, class 7 includes provenance mismatch, so every RP-031 and T1/T2 class maps to one |
| X-3 | major | fixed (closeouts part here; RP-031 part in the RP-031 note) | §2: caption on every filled table, prefix on every allowed sentence |
| X-4 | major | fixed | §1.3: path and line with commit or sha, or a word-for-word copy committed first |
| X-5 | minor | fixed | §1.4: counts in words; recount 288 and 48/25/10/9/16 reproduced without any pattern |
| L-1 | major | fixed | §2 L-1: one pooled figure; segmented lines are one line |
| L-2 | major | fixed | §2 L-2: counts-only row, build and key check |
| L-3 | major | fixed; waiting step: research lead names each analysis file before T6 | §2 L-3 |
| L-4 | major | fixed | §2 L-4 |
| L-5 | major | fixed | §2 L-5 |
| L-6 | major | fixed | §2 L-6 |
| L-7 | minor | fixed | §2 L-7 |
| L-8 | minor | fixed | §2 L-8 |

Counts in this note: 13 findings (10 major, 3 minor); 13 fixed; 0 deferred; 0 rejected.
