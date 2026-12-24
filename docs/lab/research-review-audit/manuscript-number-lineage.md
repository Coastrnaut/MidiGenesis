# Where the numbers of the main paper come from

**Answer (2026-12-23).** Every number a claim rests on in the abstract, the main results (Sections 5 and 6) and the conclusions
(Sections 7.1 and 7.2) of `docs/lab/paper/manuscript.md` has a row that reads it again from a source, except one side count (line 1152, below). No count, test or interval
of X1 to X8 or RC1 differs from its source. Four places elsewhere differ: one effect size of an earlier study (line 958) and the size of
the literature register (lines 1781 and 1785). The paper was not changed.

The table is `manuscript-number-lineage.tsv`: one row for each number and place, 1,763 rows, in the form of `rp289-number-lineage.tsv`.
1,390 match, 369 were only compared with a report, 4 differ. The base is `4f9f987a89`. The check also ends without a failure on the
paper of `origin/research/paper` at 19:19 EST.

    python -I docs/lab/paper/tools/number_lineage.py --paper docs/lab/paper/manuscript.md --table docs/lab/research-review-audit/manuscript-number-lineage.tsv

It ends with "failures 0". In a copy of the paper with ten changed numbers it reported all ten (`125-planted.py`).

**What checked these numbers before.** No check ran by itself: the MG-824 drift check found no markers in this paper on 2026-12-12, so it
compared nothing. RP-413 recomputed 874 values of both papers once, by hand-copied values; it does not read the paper again.

## Sections

"Left" counts digits without a row. Those looked at are settings, limits, confidence levels, seeds, item and key numbers, prices
allowed, values of other people's work, and repeats of a number that has a row close by. They were sorted by eye, not by a program.

| Section | State | Rows | Left |
|---|---|---|---|
| Abstract and first block | done | 44 | 6 (the 400 USD plan, "failed cells count 0") |
| 1 to 3 Introduction, related work, system | counts of ours done; values of other works not | 69 | 100 |
| 4 Methods | partly: build, briefs, commands; not the statistics settings | 13 | 131 |
| 5 X1 to X8 and earlier studies | done | 411 | 139 |
| 6.1, 6.2 RC1 | done | 750 | 213 |
| 6.3 Table 11 | partly: ten counts; caps and item numbers not | 10 | 134 |
| 6.4 Later studies | done | 201 | 154 |
| 7 Conclusions | done | 109 | 36 |
| 8 Limitations | counts done | 119 | 193 |
| 9, 10 Claims not made, plans | partly; the rest are plans | 13 | 92 |
| Reproducibility | done | 24 | 15 |

**Corrected in the paper and in the table by the lead, 19:30 EST:** all places below.

## Numbers that differ

| Line | Paper | Source | Proposed sentence |
|---|---|---|---|
| 958 | by prompt r is -0.90 | -0.894 in the record of 2026-11-30 the sentence names (one mean over the seeds for each of 29 prompts) | "by prompt r is -0.89". The value -0.90 belongs to the later file of 2026-12-06, or to medians. The other three values of the sentence match the named record. |
| 1781 | 9 of today's 533 have none | 7 of 534 (`sources.json`) | "7 of the 534 of 2026-12-23 have none" |
| 1785 | the register now holds 533 | 534 | "so the register then held 533; it holds 534 since the evening of 2026-12-22" |

## Compared only with a report

The 369 rows with status "report" have no data file that this work found or could read. The main groups:

- intervals and comparisons made after the runs (T1, T1b, RR, P3, O, P2): the recomputed column of `rp413-statistics-recheck.tsv` (71);
- the supplement table R-1 to R-6: `rp-paid-items.md` (59); spend totals and the Linux step: the rulings and closing records;
- 58 plans accepted after a second repair turn, 16 of them Qwen: `fact-audit-D.json`. The Qwen file is lost, so the 16 cannot be counted again;
- later exploratory checks: their own pages in this folder.

**No source found:** "the simple fact check: 34 of 97" (line 1152, E47). The "78 MGL-named tests" and "32 of the 53 keywords"
(Section 3.2) were compared with an old audit only.

## Limits
- "Match" means equal to the source at the printed precision. It does not say that the source is right. E43 and E63 are "not run". No request log was opened.
- For 318 rows a work table `125-*.tsv` stands between the row and the raw files. These tables are outside the repository; if that
  folder goes, the rows report a missing source.

## Changes the tool needs (described, not made)
1. `WORDS` knows few number words; "two", "three", "five" and "eleven" stop it.
2. It cannot read `.jsonl` or comma `.csv`, and `other()` cannot open a second JSON file. The work tables exist for this reason.
3. `number()` returns text and refuses a minus sign or two numbers in one gap.
4. Values such as 7.6e-6 and table lines that differ only in digits need longer anchors.

Scripts and work tables: `C:/GIT/MidiGenesis-tmp/research-r/R125/`. `125-build.py` writes the table from the `125-rows-*` files, `125-left.py` lists what has no row.
