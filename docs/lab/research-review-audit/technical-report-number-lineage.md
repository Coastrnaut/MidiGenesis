# Where the numbers of the technical report come from

Group R126, 2026-12-23. Paper: `docs/lab/paper/technical-report.md`. Table: `technical-report-number-lineage.tsv`, one row per number and place.

**Answer.** The table has 2,254 rows. 2,252 numbers agree with their source at the precision printed and 2 do not. The check ends
with "failures 0". 1,904 rows are read or recomputed from result data. The other 350 are compared with a report or a ledger entry
only: they show that the text was copied correctly, not that the source is right. No number was changed.

**What already checked these numbers.** `check_tables.py` looks at table shape, `build_sources.py` and `integrate.py` at citations.
`tests/r6/paper` tests citations, claim rules, marked numbers and fixtures. None of them compares this report's numbers with the results.

Run: `python -I docs/lab/paper/tools/number_lineage.py --paper docs/lab/paper/technical-report.md --table docs/lab/research-review-audit/technical-report-number-lineage.tsv`

**Planted changes.** Ten rows spread over the table: one number changed in a copy of the paper each time, and the tool reported all 10.
The same was done in memory for every row when the table had 2,229 rows: none was missed.

| Section | Done | Rows | Result numbers left without a row |
|---|---|---|---|
| Front matter; 3 Rationale | yes | 0 | 0 (no result of our own) |
| 1 Related work | yes | 19 | 0 of our own; numbers from other papers are left out |
| 2 System | yes | 44 | 3 (18, 13 and 5 workspace tests) |
| 4 Later changes | mostly | 31 | 11 (rerun losses 0 and 0, line-ending checks, 132 pinned hashes) |
| 5 Method | mostly | 20 | 4 (1,096 commands; 27, 26.8 s; 25 ms) |
| 6.1 to 6.7 X1 to X7 | yes | 272 | 3 (44 of 44 files, line 1035; 3 outputs per brief, line 853) |
| 6.8 X8 | mostly | 634 | 23 (13 from git, 6 note counts, 4 of a repeat that left no file) |
| 6.9 to 6.11 | mostly | 124 | 3 (20 items fixed; 2 of 4 songs) |
| 7.1 RC1 entries | mostly | 389 | 3 (3 never started, 4 failed, 7 not run) |
| 7.2 Grades; 8 Blocked arms | yes | 106; 14 | 0 |
| 9 Limits | mostly | 67 | 5 (15 songs, 50 items, 25 ms, 2 of 4) |
| 10 Reviews | mostly | 63 | 2 (551 statements, 8.13 expected by chance) |
| 11 Reproducibility | mostly | 12 | 4 (0 of 20 and 20 of 20 fixtures) |
| 12 Notes | yes | 3 | 0 |
| Merged MG-621 note | mostly | 397 | 6 margins in the acceptance table |
| Merged baseline | partly | 59 | about 100: costs and request counts (their log is lost), lab trials |
| Merged regrade sheet | no | 0 | not done: a planning sheet; it says itself that it holds no result |

Left out on purpose: dates, section, item and table numbers, versions, limits, settings and counts written as words.
The lists of numbers left were made by reading, so a few may be missing.

**Corrected in the paper and in the table by the lead, 19:30 EST:** both places below.

## Numbers that differ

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
- Section 6.11 and P1: `p1/RESULTS.md` and an older copy of `baseline.md`. The spend log is lost.
- Sections 2 and 9: strategy, tool and metric counts from the same baseline inventory. Metrics (39, 110, 118, 124, 153) come from the registry in git.
- Sections 4, 8 and 9: later checks, from their pages in this folder.

By hand, without a row: the code distance in lines 1219 to 1226 was run again with git and agrees in all 13 numbers.

## What the tool would need for this paper (not changed)

1. A row reads one source. Sums over several logs (1,096 = 336 + 144 + 616) and over the five audit files cannot have a row.
2. It knows only five number words, so "Eleven check entries" or "E15 four" cannot have a row.
3. `number()` does not read a sign; the sign has to stand in the text before it.
4. It cannot ask git for a difference between two commits. A `.jsonl` file is available as text only.

Scripts: `C:/GIT/MidiGenesis-tmp/research-r/R126/`. No sealed or closed path is a source of any row.
