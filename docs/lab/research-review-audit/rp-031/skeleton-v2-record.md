# RP-031 skeleton v2 record: waiting step 1 applied as a new file

Written 2026-12-11 00:08 EST by a doc-only research agent, before any slot was filled and before T6. Outcome blind: no
run output, cells file, lane log, room.log, rulings-2026-12-10.md, t1-report.md, MidiGenesis-out or held-out path was
read; no git log subject was asked for. 0 USD; no build, binary run, token or send. Not committed by the writer.

- Base: `docs/lab/paper/v2/rp031-report.md`, git-blob sha256
  3f1b638f50cbd42c8ebe5d200991db7023031c3586d696184bd1d82f21145682 (the blob pinned in the fill record and in note 001;
  the worktree copy has the same bytes).
- New file: `docs/lab/paper/v2/rp031-report-v2.md` (no earlier v2 existed). The base file is not edited.
- Changes made, from: `rp-031/fill-record-deviation-001.md` X-3 and R-2, `rp-031/fill-record-deviation-002.md` m-2,
  and step 1 of `lanes/exploratory-closeouts-deviation-002.md` §1.8. `lanes/exploratory-closeouts-deviation-003.md`
  adds no skeleton change.

## 1. Diff summary

Only these changes; every other byte is the base's (48 changed or added lines in a line diff: 10 changed, 38 added).

1. The label " (exploratory, owner 2026-12-09; not confirmatory evidence)" appended to the ten headings named in X-3:
   `### T1.`, `### T2.`, `### T3.`, `### T3b.`, `### T4.`, `### T5.`, `### T6.`, `### T7.`, `### T8.` and
   `## 7. Cost per cell for Round 7`.
2. `### T2b.` added after T2's caption line ("Counts out of the arm's cells. ..."): the heading (label included), the
   table with the six arm rows (A, B, C, D (selected plan), C2, var-A) and the five class columns (classes 3-7 of the
   shared class list, note 001 §1.2 of the closeouts notes: not run (funds), not run (cap), not run (time), stopped
   mid-cell, provider-side), and the caption exactly as in note 001 R-2.
3. The m-2 balance sentence added as the line right after "PP rows drop them." in the T2b caption, word for word.
4. `### T4b.` added after T4's caption line ("Differences are C minus ..."): heading (label included), the three
   comparison rows with the columns "pairs with either arm in classes 3-6" and "pairs with either arm in class 7", and
   the caption exactly as in note 001 R-2.

The title's status words "SKELETON, no results", the registered sections (§1, §2, §5, §8-§10) and every existing table
are unchanged.

## 2. Count method in words

As in shared rule §1.4 (closeouts note 001) and fill record §2: look at every line of the file that starts with `|`;
skip separator lines (cells made only of dashes and colons); in every other line count the cells that are empty or
hold only spaces; add the counts table by table, a table belonging to the heading above it. Header rows hold no empty
cell. Pre-filled cells (T1 arm R cost, the "—" Holm cells of T4's PP rows) are not empty. Headings and captions are not
table cells. The file has no "{...}" placeholder: its six lines with braces are all inside the registered §5 command
text (JSON arguments), not slots, the same six lines as in the base. The fill record's optional awk command was run on
both files as a check and agrees with the hand rule.

## 3. Count

| Table | Base (3f1b638f...) | v2 |
|---|---|---|
| §3 Provenance and C2 | 16 | 16 |
| §4 Attempt ledger | 11 | 11 |
| T1 | 69 | 69 |
| T2 | 56 | 56 |
| T2b | (none) | 30 (6 rows x 5) |
| T3 | 36 | 36 |
| T3b | 25 | 25 |
| T4 | 45 | 45 |
| T4b | (none) | 6 (3 rows x 2) |
| T5 | 4 | 4 |
| T6 | 4 | 4 |
| T7 | 10 | 10 |
| §7 | 12 | 12 |
| **Total** | **288** | **324** |

324 equals the expected recount in note 001 X-3 (288 + 30 + 6). No difference to explain.

## 4. Hash

`docs/lab/paper/v2/rp031-report-v2.md`: sha256 over its LF bytes (0 carriage returns, 386 lines)
**9f65d7524fa9ee6be18ab203e6f3832f9577f2d6e7ccddccd5c3ee56e24f5eb7**. Once committed with LF, its git blob gives the same
sha256 (`git show HEAD:docs/lab/paper/v2/rp031-report-v2.md | sha256sum`).

## 5. Left to the research lead

- Commit before Fri 2026-12-11 06:00 EST or T6, whichever comes first (§1.8: step 1 counts done only by its commit time).
- Re-pin: the fill record §1 still names `rp031-report.md` at blob 3f1b638f...; the lead records that the fill uses
  `rp031-report-v2.md` at the sha256 above, as the spec edge case "the skeleton's sha changes before T6" requires (or
  copies v2 over the base, which gives the same blob). This writer edits no existing file.
