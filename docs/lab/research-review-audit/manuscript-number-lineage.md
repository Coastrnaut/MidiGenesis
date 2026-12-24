# Where the numbers of the main paper come from

**Answer (2026-12-23).** Every number a claim rests on in the abstract, the main results (Sections 5 and 6) and the conclusions
(Sections 7.1 and 7.2) of `docs/lab/paper/manuscript.md` has a row that reads it again from a source. No number of the paper differs
from its source today. Four places differed at first; they were corrected on 2026-12-23 (below).

**After the move of 2026-12-23.** Much of the main paper went to the technical report, and each number row went with its text. This table now has 991 rows (833 match, 158 compared with a report); 28 rows of the old Section 10.3 are in `candidate-studies-number-lineage.tsv`. The counts below describe the table before the move.

The table is `manuscript-number-lineage.tsv`: one row for each number and place, 1,873 rows, in the form of `rp289-number-lineage.tsv`.
1,589 match and 284 were only compared with a report. Checked on the paper of commit `91d5fca1da`.

    python -I docs/lab/paper/tools/number_lineage.py --paper docs/lab/paper/manuscript.md --table docs/lab/research-review-audit/manuscript-number-lineage.tsv

It ends with "failures 0". In copies of the paper with one changed number each it reported all ten changes in the first rows
(`125-planted.py`) and all five in the rows added later (`133-plant.py`).

**Second pass (group R133).** 114 rows are new: Sections 4, 9 and 10, Table 11, and the count "34 of 97" (E47). 87 old rows have
another source now; none of them was wrong. 84 of these had been compared with a report and now read result data. The other three are
line 1334 ("481") and line 1409 ("491", "481").

**What checked these numbers before.** No check ran by itself: the MG-824 drift check found no markers in this paper on 2026-12-12, so it
compared nothing. RP-413 recomputed 874 values of both papers once, by hand-copied values; it does not read the paper again.

## Sections

"Left" counts digits without a row, without dates, section and table numbers. Most are settings of single runs, item and key numbers,
values of other people's work, and repeats of a number that has a row close by. They were sorted by eye, not by a program.

| Section | State | Rows | Left |
|---|---|---|---|
| Abstract and first block | done | 44 | 6 |
| 1 to 3 Introduction, related work, system | counts of ours done; values of other works not | 69 | 105 |
| 4 Methods | done: build, briefs, statistics settings, deviations, commands | 45 | 113 |
| 5 X1 to X8 and earlier studies | done | 411 | 150 |
| 6.1, 6.2 RC1 | done | 752 | 216 |
| 6.3 Table 11 | done: counts, costs and caps | 59 | 88 |
| 6.4 Later studies | done | 201 | 154 |
| 7 Conclusions | done | 109 | 36 |
| 8 Limitations | counts done | 119 | 204 |
| 9, 10 Claims not made, plans | done: result numbers, planned sizes and money | 44 | 63 |
| Reproducibility | done | 24 | 18 |

**What "match" means for a setting or a cap.** The source is the record or the code that set it. The row shows that the paper gives the
setting as recorded. It does not show that a run kept it.

**Corrected in the paper and in the table by the lead, 19:30 EST:** all places below.

## Numbers that differed (corrected)

| Line | Paper | Source | Proposed sentence |
|---|---|---|---|
| 958 | by prompt r is -0.90 | -0.894 in the record of 2026-11-30 the sentence names (one mean over the seeds for each of 29 prompts) | "by prompt r is -0.89". The value -0.90 belongs to the later file of 2026-12-06, or to medians. The other three values of the sentence match the named record. |
| 1781 | 9 of today's 533 have none | 7 of 534 (`sources.json`) | "7 of the 534 of 2026-12-23 have none" |
| 1785 | the register now holds 533 | 534 | "so the register then held 533; it holds 534 since the evening of 2026-12-22" |

## Compared only with a report

The 284 rows with status "report" have no data file that this work found or could read. The main groups:

- the scores of the supplement blocks R-1 to R-6 (medians, ranges, cells at 1): `rp-paid-items.md` (43). The number of cells and of
  cells with a value now comes from the cells themselves;
- 58 plans accepted after a second repair turn, 16 of them Qwen: `fact-audit-D.json` (28). The Qwen file is lost, so the 16 cannot be counted again;
- spend totals and the Linux step: the rulings and closing records;
- cut role answers in RR-3 and RR-5 (89 and 84, line 1520): `slot-k-notes.md`. They were not counted again;
- five bootstrap limits (0.52 in line 1142, 0.038 in 1172, 0.408 in 1495, 0.112 and 0.284 in 1616): the pages of the later checks. A new
  draw gave limits within 0.01 of the printed ones, but not the same last digit;
- later exploratory checks: their own pages in this folder. "78 MGL-named tests" and "32 of the 53 keywords" (Section 3.2) come from an old audit.

The intervals of T1, T1b, RR-1, P3, O and P2, the pooled rows, the three direct attempts (line 1607), the repair calls (line 1616) and
the two sets of 300 plans (line 1913) were worked out again from the state of each cell (`133-comparisons.py`). All agree with the
paper, up to the draw of the limits just named.

**"The simple fact check: 34 of 97"** (line 1152, E47) had no source before. It was counted again from the recorded E47 replies and is right.

## Limits
- "Match" means equal to the source at the printed precision. It does not say that the source is right. E43 and E63 are "not run". No row reads a request log.
- For 410 rows a work table `125-*.tsv` or `133-*.tsv` stands between the row and the raw files. These tables are outside the repository; if that
  folder goes, the rows report a missing source.

## Changes the tool needs (described, not made)
1. `WORDS` knows few number words; "two", "three", "five" and "eleven" stop it.
2. It cannot read `.jsonl` or comma `.csv`, and `other()` cannot open a second JSON file. The work tables exist for this reason.
3. `number()` returns text and refuses a minus sign or two numbers in one gap.
4. Values such as 7.6e-6 and table lines that differ only in digits need longer anchors.

Scripts and work tables of the second pass: `C:/GIT/MidiGenesis-tmp/research-r/R133/`; `133-build.py` writes both tables. First pass: `C:/GIT/MidiGenesis-tmp/research-r/R125/`. `125-build.py` writes the table from the `125-rows-*` files, `125-left.py` lists what has no row.
