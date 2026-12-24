# Where the numbers of the technical report come from

Groups R126 and R133, 2026-12-23. Paper: `docs/lab/paper/technical-report.md`. Table: `technical-report-number-lineage.tsv`, one row per number and place.

**Answer.** The table has 2,510 rows. All agree with their source at the precision printed, after four were corrected (below). The check ends
with "failures 0". 434 rows read a page, an audit file or a ledger entry: they show that the text was copied correctly, not that the
source is right. The others read result data, code or a file made from them.

**After the move of 2026-12-23.** Text from the main paper came in with its number rows. The table now has 3,751 rows: 3,559 match, 192 were only compared with a report. The counts in the other paragraphs describe the table before the move.

**Second pass (group R133).** 256 rows are new: result numbers that had none, method settings, the acceptance table of MG-621 and the merged
baseline. 63 old rows of the merged baseline have another source now. They had been compared with an older copy of the same text, which
proves nothing; they now read the pinned code, catalogue, ledger or hand-off page. None of them was wrong.

**What already checked these numbers.** `check_tables.py` looks at table shape, `build_sources.py` and `integrate.py` at citations.
`tests/r6/paper` tests citations, claim rules, marked numbers and fixtures. None of them compares this report's numbers with the results.

Run: `python -I docs/lab/paper/tools/number_lineage.py --paper docs/lab/paper/technical-report.md --table docs/lab/research-review-audit/technical-report-number-lineage.tsv`

**Planted changes.** Ten rows spread over the table: one number changed in a copy of the paper each time, and the tool reported all 10.
The same was done in memory for every row when the table had 2,229 rows: none was missed. Five more, all in rows of the second pass, were reported too.

| Section | Rows | Result numbers left without a row |
|---|---|---|
| Front matter; 3 Rationale | 0 | 0 (no result of our own) |
| 1 Related work | 19 | 0 of our own; numbers from other papers are left out |
| 2 System | 72 | 0 |
| 4 Later changes | 41 | 2 (rerun losses 0 and 0, line 682) |
| 5 Method | 60 | 0 |
| 6.1 to 6.7 X1 to X7 | 302 | 0 |
| 6.8 X8 | 653 | 4 of a repeat that left no file; the zero cells of lines 1160 to 1164 |
| 6.9 to 6.11 | 126 | 1 (20 of items 1 to 23 fixed, line 1408) |
| 7.1 RC1 entries | 389 | 3 (3 never started, 4 failed, 7 not run) |
| 7.2 Grades; 8 Blocked arms | 106; 14 | 0 |
| 9 Limits | 77 | 0 |
| 10 Reviews | 66 | 0 |
| 11 Reproducibility; 12 Notes | 16; 3 | 0 |
| Merged MG-621 note | 401 | 0 |
| Merged baseline | 165 | see the next section |
| Merged regrade sheet | 0 | not done: a planning sheet; it says itself that it holds no result |

Left out on purpose: dates, section, item and table numbers, versions, places in code files, and counts written as words.
The lists of numbers left were made by reading, so a few may be missing. For a setting or a limit the source is the record or code that set it.

## The merged baseline: what still has no source of its own

The spend log of the early provider runs is lost. Many of its figures were also written down elsewhere at the pinned commit: in
`docs/round4/handoff.md`, `.autonomy/ledger.json`, `docs/lab/pipeline-map.md`, `docs/lab/p1/PLAN.md` and the caps in
`tests/tools/real_validation.cpp`. Those rows now read these files. No other record was found for the following, and nothing was guessed:

- MG-375 per window: 137 and 3, 132, 2 and 6, 104 and 36, 70 of 70;
- request counts 393, 627, 40 and about 1,425; tool calls 13 (Qwen) and 86; 83 of 101;
- costs 1.337, 9.46, 0.041, 0.069, 0.034265 and 62.207 USD; the factor 2.3; 6.5 hours;
- 1,059 and 468 passed tests, 7,524 of 8,208, 60 s, 78 `mgl` tests, the split into 2,268 and 324 runs, 76 and 8 reasons (line 2860).

Where such a number has a row, the row still compares it with the older copy of the text (19 rows). The reruns of 2026-12-08 in
`MidiGenesis-out/evidence` are other runs and are not a source for these figures.

## Four more numbers that differed (corrected in the report and the table on 2026-12-23, after this count)

| Line | Paper | Source | Replacement |
|---|---|---|---|
| 788 | so about 25 ms per command | 26.82 s / 1,096 commands = 24.47 ms | "so about 24 ms per command" |
| 1919 | (about 25 ms per logged command | the same | "(about 24 ms per logged command" |
| 2791 | 12 tool defects listed | `docs/lab/mcp-trial.md` numbers 11 errors, then 12 proposals | "11 tool defects listed" |
| 2856 | references about 589 distinct S-IDs | 612 at the pinned commit and at two others tried | "references about 612 distinct S-IDs" |

Line 2853, "Seed list has 5 entry points": the pinned `seed-literature.md` lists six works. This may be a different way of counting, so it has no row.

## Numbers that differed (corrected in the paper and the table on 2026-12-23)

| Line | Paper | Source | Proposed sentence |
|---|---|---|---|
| 1572 | 50 run lines | 49 lines with `run-all --only` in `rc1/offline/operator.log`; E39 has one of them | "The operator log has 49 run lines and notes one more run, E39's run of record, by its start and end only: E15 four; ..." |
| 2831 | Qwen + tools 28/30 | 28 accepted, 31 failed (`x8-results.json`); Table T10 already says so | "Qwen + tools 28/30 (31 failed in the recorded cells; see Table T10)" |

Not errors of the paper, but worth knowing:
- Line 2185, 551 verified statements: right. The five audit files add up to 551, 30 and 5, which is 586. The fix log and the ledger say 531.
- Line 2146, 27 works without a DOI or arXiv number: right for 2026-12-12. Today's register has 26.
- Line 1113, "-0.36 to 0.30": the values are -0.3533 and 0.2927. The paper widens the range outward, which "lies within" allows.
- Line 2253, 2,007 and 921 tests: found in the engineering ledger. `v2/reproduction-C.md`, named in the same bracket, does not mention a gate.

## Compared with a report only

- Section 7.1: intervals for E04 and E50 (`stats-check.md`) and counts taken from review pages for E05, E08, E10, E11, E31, E34, E42, E47, E59, E64 and E65.
- X8 repair turns (48, 77, 58, 125): the audit file of 9b6750ccc. The raw Qwen record is lost.
- Section 6.11 and P1: `p1/RESULTS.md` and the hand-off page. The spend log is lost.
- Sections 2 and 9: strategy, tool and metric counts from the pinned catalogue and coverage pages. Metrics (39, 110, 118, 124, 153) come from the registry in git.
- Sections 4, 8 and 9: later checks, from their pages in this folder.

The code distance in lines 1219 to 1226 was run again with git and agrees in all 13 numbers. Its rows read the output saved in `133-git.tsv`.

## What the tool would need for this paper (not changed)

1. A row reads one source. Sums over several logs (1,096 = 336 + 144 + 616) and over the five audit files need a work table in between.
2. It knows only five number words, so "Eleven check entries" or "E15 four" cannot have a row.
3. `number()` does not read a sign; the sign has to stand in the text before it.
4. It cannot ask git for a difference between two commits. A `.jsonl` file is available as text only.

Scripts and work tables: `C:/GIT/MidiGenesis-tmp/research-r/R133/` and, for the first pass, `C:/GIT/MidiGenesis-tmp/research-r/R126/`. No sealed or closed path is a source of any row.
