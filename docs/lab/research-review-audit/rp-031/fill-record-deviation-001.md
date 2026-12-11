# RP-031 fill record, note 001: fixes to the non-writer review, before any slot was filled

Date: 2026-12-10 (EST), written before any slot of `docs/lab/paper/v2/rp031-report.md` was filled and before T6.
Doc-only research record.

- Applies to: `rp-031/fill-record.md` at commit 9aeddb55b, git-blob sha256
  93d51c12a0db56261b3f81099a1ea27a77c06c677251d58f6d5867bb1194f023, and the skeleton
  `docs/lab/paper/v2/rp031-report.md` at commit 80cbdef5a, git-blob sha256
  3f1b638f50cbd42c8ebe5d200991db7023031c3586d696184bd1d82f21145682 (both unchanged at the time of writing).
- Findings from: `lanes/review-closeout-shells.md` at commit bc4958751, git-blob sha256
  7c4ce6e1a1e060b584430c10399c681b97bc6b3beb9e8c30dba50c4debe358d4: X-1..X-5 as they apply to RP-031, and R-1..R-10.
- Shared rules: `lanes/exploratory-closeouts-deviation-001.md` §1 (rounding, the one class list, lead facts, counting in
  words) applies here in full and is not restated.
- Precedence: where this note and the fill record differ, this note governs. Nothing here changes a registered text
  (`rp031-protocol.md`, `paid-supplement-draft.md`, `rp031-stage1-commands.md`) or a registered section of the report
  (§1, §2, §5, §8-§10). Where a registered rule stays, the fix is a fill rule or a disclosure only.
- Exposure statement: as in `lanes/exploratory-closeouts-deviation-001.md` (no run output, cells file, lane log,
  rulings-2026-12-10.md, MidiGenesis-out or held-out path read; 0 USD). One committed input file was read for R-6:
  `scripts/experiments/prompt_attributes.json` (a property of the briefs, no outcome).

## 1. Fill rules

### X-3 (RP-031 part): the exploratory label on every table

Skeleton edit, exact text, made by the research lead before T6 (waiting step; this writer edits no existing file):

1. Append " (exploratory, owner 2026-12-09; not confirmatory evidence)" to each of these headings: `### T1. ...`,
   `### T2. ...`, `### T3. ...`, `### T3b. ...`, `### T4. ...`, `### T5. ...`, `### T6. ...`, `### T7. ...`,
   `### T8. ...` and `## 7. Cost per cell for Round 7`.
2. Add the two tables of R-2 below.

Then re-pin the skeleton blob in the fill record and recount under the spec edge case "the skeleton's sha changes before
T6". Headings are not table cells, so edit 1 leaves the count at 288; edit 2 adds 36 empty cells (T2b 30, T4b 6), so the
expected recount is **324**. If the edit has not landed at T6, the T2b and T4b tables are filled in a new section of the
fill record instead, each table copied out of the report carries the label in its caption, and the review sheet records
the gap.

### R-1: cells with 1 to 4 realised seeds

A cell realises only when all 5 engine seeds give a song (skeleton T2, step 8). A cell with 1 to 4 realised seeds does not
realise: it is a failed cell (class 1, model outcome), 0 under ITT and dropped under PP, as step 9 already says for a
failed cell. No mean of `share` over fewer than 5 seeds is reported anywhere. T7 notes list such a cell as "realised
seeds k of 5: s1 s3 ..." with the seeds that worked. This is a reading of the registered text, not a new rule.

### R-2: zeros that are not model outcomes (disclosure only; the registered ITT rule stays)

Under the registered rule, cells not run for funds, cap or time, stopped mid-cell or provider-side count 0 under ITT
beside model failures. Blocks ran A+B, D, C, then C2 and the variance block, so stops near the end of the window fall on
arm C first. Two tables, added by the X-3 skeleton edit:

After T2's caption:

```
### T2b. Cells not counted as model outcomes, per arm (exploratory, owner 2026-12-09; not confirmatory evidence)

| Arm | not run (funds) | not run (cap) | not run (time) | stopped mid-cell | provider-side |
|---|---|---|---|---|---|
| A | | | | | |
| B | | | | | |
| C | | | | | |
| D (selected plan) | | | | | |
| C2 | | | | | |
| var-A | | | | | |

Classes 3-7 of the shared class list (`docs/lab/research-review-audit/lanes/exploratory-closeouts-deviation-001.md` §1.2).
T2's "uncertain" column equals class 6 uncertain cells; its "not started" column equals classes 3, 4 and 5. Under the
registered ITT rule these cells count 0; they are not observed model failures. PP rows drop them.
```

After T4's caption:

```
### T4b. Pairs holding a zero that is not a model outcome (exploratory, owner 2026-12-09; not confirmatory evidence)

| Comparison | pairs with either arm in classes 3-6 | pairs with either arm in class 7 |
|---|---|---|
| C vs A | | |
| C vs B | | |
| C vs D | | |

These zeros are counted 0 by the registered ITT rule; they are not observed model failures. The PP rows are the only
view without them. Blocks ran A+B, D, C, then C2 and the variance block, so stops near the end of the window fall on arm
C first, which biases the ITT comparisons C vs A, B and D against C.
```

No imputation, replacement or other analysis is added.

### R-3: attempts, classes and keys

- Record attempt: the first attempt that produced model output is the cell (the same rule as RP-210 210-8). Earlier
  attempts that sent nothing or got only a zero-token refusal are class 2 (operational). A checkpoint replay of a stage 1
  attempt into a stage 2 folder is not a new attempt.
- A mid-cell stop (class 6) is a failed cell under ITT at its charged cost (limitation 4) and is never resent; a later
  attempt of that cell, if one exists, is listed and never used.
- The skeleton §4 classes map to the shared list:

| §4 class | Shared class | ITT | PP |
|---|---|---|---|
| `ok` | 1 | value | value if it realised |
| `failed brief (model outcome, ITT)` | 1 | 0 | dropped |
| `usage refusal, nothing sent` | 2 if the cell was rerun; 3 if not | the rerun decides; 0 if class 3 | dropped if class 3 |
| `cap refusal before dispatch` | 4 | 0 | dropped |
| `not started (room)` | 4 | 0 | dropped |
| `skipped by ruling` | 4 for a cell; no class for an attempt that is not a cell (`connect`, `s0`) | 0 for a cell | dropped |
| `uncertain, not resent` | 6 | 0 | dropped |
| not started at the hard stop | 5 | 0 | dropped |
| line `not_run / provenance_mismatch` (step 3) | 7 | 0 | dropped |

- Trace table columns (fill record §4) at fill: Slot id | Value | File | Out-repo commit | sha256 | §5 step | stage
  (`s1` or `s2`) | key | attempt | class. "key" is filled for every §3 line and every §4 attempt, from a lead fact cited
  under shared rule §1.3.

### R-4: the field behind every result column

| Column | Field and set |
|---|---|
| charged USD (T1, §4, §7) | billed USD from the redacted wire log, summed over every request of every attempt of the cell. Booked worst cases of zero-token refusals appear only in the §4 totals row, labelled "booked, not billed" |
| input tokens, output tokens | per-request usage counts in the wire log, summed over the cell's requests |
| cache tokens | cache read and cache write tokens, each summed over the cell; shown "read / write", each with its own median |
| calls | every dispatched request of the cell, including retries and repair turns |
| repairs | the route's repair-turn count of the record attempt |
| arm D (per brief, k plans) | sum over the k = 10 plans of the brief for cost, tokens, calls and wall time |
| wall time s | first dispatch to last result of the record attempt (for D, summed over the 10 plans) |
| tool-call share | cells whose wire log shows at least one tool call in a response, out of cells whose requests offered tools (a non-empty tools list in the request); written "k of n (share)" |
| cells (T1, §7) | cells whose record attempt dispatched at least one request (classes 1, 6 and 7); classes 3-5 sent nothing and are not in the cost medians |

Waiting step (before any wire log or result.json is opened, no outcome needed): the filler writes one dated line in the
fill record naming, for each row above, the exact field name and the frozen source file and line at 3190b5597 that
writes it. A column whose field cannot be named reads "unknown (field not named before the fill)".

### R-5: medians and the optional interval

Medians and ranges follow shared rule §1.1 item 5, computed by hand from the sorted list (or by any command whose output
equals that rule on the same list); the trace row cites the file holding the list and its sha256. The optional interval
of step 10 is **not reported** for any arm.

### R-6: briefs with no stated e63 attribute

Counted now from `scripts/experiments/prompt_attributes.json` (git-blob sha256
4059abe73dad8aba4b20c9d9ee05362e12cbadb6fa787a68f0898ed27284c2c7, the same at the freeze commit 3190b5597 and at
research/paper HEAD), counting an attribute as stated when its `source` is `text` (the skeleton's "null = not
text-stated"): each of P001-P030 states 1 to 3 of `key_tonic`, `mode`, `tempo`, `metre`. **0 briefs** have no stated
attribute, so `share` is defined for every realised song and no brief is left out. If the tool still returns a null
`share` for a realised song, that slot stops and is reported to the lead (as FR-012); no value is set.

### R-7: arm R row

At fill, arm R's cells are written: cells = the number of arm R cells; range = "n/a (design: 0 USD)"; input, output and
cache tokens, calls, repairs, wall time and tool-call share = "n/a (offline arm, sends no request)". These count as filled.
"Tools offered" is the request field named in R-4.

### R-8: review sample

Rejected as a conflict: the spec sets a minimum ("at least every number in T3, T4 and §7 and a sample of 10 other
cells"); the fill record's fixed rule (every third filled T7 cell from P001, about 100 cells) meets it and is chosen
before any value. No spec edit is needed; the fill record's rule is the sample.

### R-9: method-8 pin

No RP-031 slot prints a paired proportion interval: T4 uses the Wilcoxon test with a Hodges-Lehmann bootstrap interval,
and T5 and T6 are descriptive. The method-8 pins (fill record §3) guard the frozen code only. FR-006's check reads "no
slot uses the paired proportion interval; no method-10 number added". If a slot is later found to use it, the filler
names the slot in the review sheet.

### R-10: stage 1 and stage 2 cells

The trace table's stage and key columns (R-3) show the source per cell. T7 notes mark "s1" for P001-P006 in every arm
whose cell came from stage 1.

### X-1, X-2, X-4, X-5 applied

- X-1: shared §1.1. The Holm step is judged on the unrounded adjusted p against 0.05; zero-difference counts are whole.
- X-2: shared §1.2 through the R-3 map.
- X-4: shared §1.3 for every lead fact (operator log, run notes, keys).
- X-5: shared §1.4 gives the slot count in words (288 now; 324 after the X-3 edit).

## 2. Disposition table

| Finding | Severity | Disposition | Where fixed |
|---|---|---|---|
| X-3 (RP-031 part) | major | fixed; waiting step: research lead applies the skeleton edit before T6 and recounts (324) | §1 X-3 |
| R-1 | major | fixed | §1 R-1 |
| R-2 | major | fixed (disclosure only; ITT rule unchanged); same waiting step as X-3 | §1 R-2: T2b and T4b |
| R-3 | major | fixed | §1 R-3: record attempt, class map, key column |
| R-4 | major | fixed; waiting step: field-name line before any file is opened | §1 R-4 |
| R-5 | major | fixed | §1 R-5: hand median rule, interval not reported |
| R-6 | minor | fixed (counted: 0 briefs) | §1 R-6 |
| R-7 | minor | fixed | §1 R-7 |
| R-8 | minor | rejected (no conflict) | §1 R-8 |
| R-9 | minor | fixed | §1 R-9 |
| R-10 | minor | fixed | §1 R-10 |

X-1, X-2, X-4 and X-5 are disposed in `lanes/exploratory-closeouts-deviation-001.md` and applied here.
Counts in this note: 10 R findings (5 major, 5 minor): 9 fixed, 0 deferred, 1 rejected; plus the RP-031 part of X-3.
