# RP-225, RP-325, RP-326: research Python readability and regex use (lane D)

Research, 2026-12-12 (EST), branch research/clean-d from 130dbf97c. Builds on the RP-225 census
(`../rp-225/census.tsv`, 110 files, 31,345 lines) and the RP-227 regex lists (`../rp-227/python-sites.tsv`,
`../rp-227/doc-patterns.tsv`). Scope: research Python under `docs/lab` only; `scripts/experiments` is engineering's
(see [experiments-readability.tsv](experiments-readability.tsv) and [engineering-asks.md](engineering-asks.md)).

## Result in words

One research script was edited: `agents-1210b/b104-make-tsv.py`. Four of its thirteen regex calls were replaced by plain
string checks with short comments, and three small helper functions with one-line descriptions were added. Its
output did not change: run before and after on the same files, the written table and the printed lines are identical
byte for byte. No other research script was edited. Of the 110 Python files under `docs/lab`, 95 may not be edited by
research (57 are on the C++ port list, 22 have their bytes pinned by a sha256 in a record, 16 belong to engineering),
7 are one-off records that are not run again, and the b56 and b95 checkers wait for the study checks that use them.

## The edit and its equivalence check

| Line (before) | Regex call | Replaced by |
|---|---|---|
| 47 | collapse runs of white space to one space | split the text on white space and join with single spaces |
| 55 | does a word start with "owner" or "Owner" | search for both spellings and look at the character before each hit (a letter, digit or underscore means it is inside a word) |
| 137 | is the line a table row "\| NN \| text \|" | check the first characters, the two digits, the separator and the closing bar one by one |
| 246 | is the line a register row "\| X-NN \|" with X one of O, L, E, R | the same, one character group at a time |

Equivalence, on the script's own inputs (committed files and git at the lane's head):

1. `python -I docs/lab/research-review-audit/agents-1210b/b104-make-tsv.py` at the base: printed lines and the written
   `b104-coverage-rows.tsv` saved in a scratch folder; the committed table restored with `git checkout`.
2. The same after the edit.
3. Printed lines (sha256 starts `fe0cc41120b27332`, exit code 1 both times) and table (sha256 starts `213f4654bc5a00e5`,
   913 rows) are identical. Exit code 1 is the script's own count check: the paper ledger now has 771 items where the
   2026-12-10 record expected 181. That is unchanged behaviour, so the committed table is left as the dated record.
4. Extra check: each replaced test was compared with its regex on 300,000 generated strings (seed 7, including digits
   from other scripts, non-breaking spaces and near-miss table rows): 0 differences.

The old file's hash appears only in idea-inventory reading receipts (`docs/lab/idea-inventory/**/coverage.tsv`,
`receipts.tsv`, `gap-shard-3.tsv`, `claude-e1-certificate.tsv`). They record what a reader read on its date; no
check re-hashes the live file, so they stay as written.

## Regex dispositions: every research site

16 research regex calls in Python (RP-227 "replace (research)"):

| Script | Lines (before) | Disposition |
|---|---|---|
| `agents-1210b/b104-make-tsv.py` | 47, 55, 137, 246 | replaced (this lane) |
| `agents-1210b/b104-make-tsv.py` | 114, 121, 123, 126, 251, 252, 254, 271, 290 | left: they parse table cells, number ranges such as 03-07 and H1-H3, and owner-word phrases in a one-off builder that retires after X06 (RP-189); a plain rewrite is not a small change. Each has a comment-free pattern today; if the script is ever rerun for a record, rewrite then with the same before/after check |
| `agents-1210b/b56/verify_index_hashes.py` | 92, 93, 162 | replaced on 2026-12-12 (see "Second edit" below): part-file name by prefix and digit check, 64-character hex by length and `all(c in "0123456789abcdef")`, the manifest line by `split()` into five fields |

1 research doc pattern (RP-227 doc list, outside the frozen prompts): `docs/lab/paper/baseline.md:218` is gone. The file
was merged into `technical-report.md` on 2026-12-10, where the line is now 2639, a table row recording the pinned
baseline's steps. It is a record and stays as written. In plain words it runs the two CTest tests `cli.reproduce` and
`cli.mgl_corpus_reproduce`; that wording is offered for the next paper edit window.

The other 243 doc rows are in the frozen `docs/lab/round6/prompts.md` and stay as written.

## Not edited, with the reason

| Script(s) | Reason |
|---|---|
| `agents-1210b/b56/*` (3 files) | `make_fixtures.py` and `test_offline.py` have no findings and stay; `verify_index_hashes.py` was edited on 2026-12-12 (see "Second edit" below) |
| `agents-1210b/b95/*` (5 files) | protocol O, RR and T1b structure checks; their readability findings (long `main`, branchy `check_row` and `check_line`) are in `../rp-225/README.md` were fixed on 2026-12-12 (see "Second edit" below) |
| `paper/archive/review-wave1/decisions.py`, `b103/dstar_r12.py`, `b113/st_check.py`, `b126/st_check63.py`, `b64/test_draw_codes.py`, `b85r6/stats_r6.py` | one-off records, outputs saved, retire after X06; no findings |
| 57 port-list files | replaced by the C++ ports (engineering); a research script is deleted only after a committed byte-identical rerun of its replacement (RP-325) |
| 22 hash-pinned files | a record pins their bytes |
| 16 engineering-owned files (`eng-support/tools`, owner tools) | engineering's |

No research script that was considered needs a product binary or the network, so none was skipped for that reason.

## Second edit (2026-12-12, after the studies ended)

The waits are over: the owner ended the experiments, XC-09 and XC-10 are recorded (`../xc08-10-checks.md`) and no line
of O, RR or T1b runs any more. Five scripts were edited:

| Script | Change |
|---|---|
| `agents-1210b/b56/verify_index_hashes.py` | the three regex calls became two small functions (`part_number`, `is_sha256`) and one line reader (`parse_parts_line`); the long functions were split into one function per check |
| `agents-1210b/b95/check_o.py`, `check_rr.py`, `check_t1b.py` | long `main` and branchy row checks split into one function per rule |
| `agents-1210b/b95/make_fixtures.py` | one function per study |

After the edit no function in them is longer than 35 lines or has more than 14 decision points, and none uses regex.

Same output, shown three ways:

1. The scripts' own tests: `b56/test_offline.py` 8 of 8 and `b95/run_tests.py` 31 of 31, before and after.
2. `b95/make_fixtures.py` writes the same fixture files (git shows no content change).
3. Old and new scripts were run on 341 inputs: the fixtures, 240 randomly damaged copies of the b95 files and 70 damaged
   copies of the b56 folder (a deleted, changed, renamed or extra file, or a bad line in a list). Exit codes and printed
   text are the same in all 341. In 37 of them (damaged `check_o.py` inputs) the same "no row for brief" lines come in a
   different order; the old script's order also changes from run to run, because it walks an unordered set.

`b104-make-tsv.py` keeps its nine remaining regex calls: it is a one-off builder whose input was the ledger of
2026-12-10, so it cannot be rerun for a real record, and it was not touched.
