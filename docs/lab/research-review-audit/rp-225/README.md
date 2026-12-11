# RP-225: research Python readability under docs/lab (census and edit plan)

Research draft, 2026-12-10 (EST). New files only: no script or doc was edited, moved or renamed; not committed (the
research lead commits).

Owner basis (verbatim, PM relay, 2026-12-10 18:11 EST): "the repo needs to be easier to read and understand, it
shouldnt expect an understanding of regex to understand, it should only require english and basic programming skills"

## Files

| File | What it is |
|---|---|
| [census.tsv](census.tsv) | one row per tracked `.py` file under docs/lab at commit b5f1fae94, with eligibility and reason |
| [checklist.md](checklist.md) | the 10 yes/no checks a changed script must pass |

## Result in one paragraph

There are 110 tracked Python files under docs/lab (31,345 lines; the allocation's 108 / about 30,900 was an earlier
count). Only 15 (2,542 lines) may be edited under the acceptance's rules. 57 are on the Round 8 port or retire list,
22 are pinned by sha256 in the record that made them, and 16 are engineering-owned. Of the 15 eligible, 7 are one-off
records that are not run again and retire after X06 (RP-189), so they are left as they are. That leaves 8 worth
editing, all in two folders used by running studies: `agents-1210b/b56` (the offline-folder hash checker in the T6
checklist) and `agents-1210b/b95` (checks for protocols O, RR and T1b), plus `b104-make-tsv.py`. Their edits wait for
the end of those studies. So RP-225's real yield before X06 is small. Most of the readability gain under docs/lab comes
from the Round 8 ports (R8F33, R8F35, R8F36), not from editing Python that is about to retire.

## Counts by eligibility

| Eligibility | Files | Lines |
|---|---:|---:|
| port-list (R8F36 36, R8F35 with B28 20, R8F33 1) | 57 | 19,037 |
| hash-pinned (own record cites the bytes) | 22 | 5,245 |
| engineering-owned (`eng-support/` 15, `engineering/owner-tools` 1) | 16 | 4,521 |
| frozen-or-registered, code-reader, parse-failed (after the reasons above) | 0 | 0 |
| eligible | 15 | 2,542 |

Six port-list files also have code readers (for example `docs/lab/songs/fit.py` is named in five source files and
`docs/lab/cookbook/sweep.py` in a test header; the Ableton script, engineering-owned, has one in `cmake/`); the census keeps both facts. None of the 110 files is a registration
path (`rp-189/registration-paths.txt` lists no `.py` file).

## Eligible scripts: findings and planned change

| Script (under `docs/lab/research-review-audit/`) | Lines | Findings | In use before X06? | Planned change | Equivalence check |
|---|---:|---|---|---|---|
| `../paper/archive/review-wave1/decisions.py` | 67 | none | no (archive) | leave as is, retires | none needed |
| `agents-1210b/b103/dstar_r12.py` | 124 | none | no (one-off, named by `specs/rp-201-...`) | leave as is, retires | none needed |
| `agents-1210b/b113/st_check.py` | 180 | none | no (design check v6.1, output saved) | leave as is, retires | none needed |
| `agents-1210b/b126/st_check63.py` | 101 | none | no (design check v6.3, output saved) | leave as is, retires | none needed |
| `agents-1210b/b64/test_draw_codes.py` | 255 | none | with `draw_codes.py`, which is pinned | leave as is | none needed |
| `agents-1210b/b85r6/stats_r6.py` | 133 | none | no (one-off record) | leave as is, retires | none needed |
| `agents-1210b/b56/make_fixtures.py` | 122 | none | yes (fixtures of the checker) | header check only | fixture folder identical before and after |
| `agents-1210b/b56/test_offline.py` | 147 | none | yes | header check only | same pass/fail output |
| `agents-1210b/b56/verify_index_hashes.py` | 509 | 3 regex calls (lines 92, 93, 162: a part-file name with a number, a 64-character hex hash, one manifest line of five fields); long functions `verify_zip` 194-261, `check_bundle` 264-360, `main` 447-505; branchy `verify_zip` (32), `check_bundle` (53), `run_manifest_rows` (19), `main` (40) | yes: T6 checklist rows B12 and D3, `b64/runbook.md` line 103 | split `check_bundle` into one function per check kind; split `main` into argument reading and reporting; regex lines go to RP-227 (plain prefix, length and hex-digit checks) | `test_offline.py` on `make_fixtures.py` output, plus one planted good and one planted bad folder; printed report identical |
| `agents-1210b/b95/check_o.py` | 147 | long `main` 93-143; branchy `check_row` (21), `main` (34) | yes: protocol O checks | split `main` into read, check and report steps; name the row rules as small functions | `run_tests.py` on `b95/fixtures`, output identical |
| `agents-1210b/b95/check_rr.py` | 145 | branchy `check_line` (21) | yes: RR checks | split `check_line` by rule | same |
| `agents-1210b/b95/check_t1b.py` | 107 | long and branchy `main` 45-103 (27) | yes: T1b checks | split `main` into steps | same |
| `agents-1210b/b95/make_fixtures.py` | 107 | long `main` 31-103 (17) | yes (fixtures) | one function per fixture | fixture folder identical |
| `agents-1210b/b95/run_tests.py` | 59 | none | yes | header check only | same output |
| `agents-1210b/b104-make-tsv.py` | 339 | 13 regex calls (lines 47-290: spacing clean-up, an "owner" word test, table-row matching, number ranges such as 03-07 and H1-H3); branchy `main` (19) | maybe: makes `b104-coverage-rows.tsv`, cited by `rp-209/record.md` | regex to RP-227 (split on the bar character, `str.split`, digit checks); split `main` | rerun and compare `b104-coverage-rows.tsv` bytes |

Header check: a missing plain-English header (checklist item 1) is added only when the file is edited anyway; a
header-only edit to a file used by a running study is not worth the risk and waits with the rest.

## Blockers for the edits

- This run's rule: no edits to existing files while the RP-223 and RP-235 agents edit docs (lead brief, 2026-12-10).
- `b56`: after the T6 hash checks (rows B12 and D3 of `agents-1210b/b80-t6-checklist.md`) have run.
- `b95`: after the O, RR and T1b lanes have ended and their checks have run.
- `b104-make-tsv.py`: after the coverage index is final (RP-209).
- Port list: engineering's Round 8 census (R8F35; no MG id yet) replaces this feature's list when it lands.

## Method (in words)

A throwaway read-only script in a scratch folder (never committed), run with `python -I`, did this at commit b5f1fae94:

1. Listed tracked `.py` files under `docs/lab` with `git ls-files`, dropping any path with "holdout" in it.
2. Parsed each file into Python's syntax tree to count lines and functions, to find calls on the regex module (line
   numbers), functions over 50 lines, and functions with 15 or more decision points (if, loop, while, try, with,
   except, each extra and/or operand, inline if-else, each comprehension clause).
3. Took each file's sha256 and searched every tracked file for its first 16 hex characters (hash pins).
4. Searched tracked files under `src/`, `tools/`, `tests/`, `scripts/`, `cmake/` and `.github/` for the file's path
   (code readers; a lower bound).
5. Read RP-189's class and action from `rp-189/inventory.tsv`.
6. Put each file in a group by folder from the Round 8 plan text (research decisions D1 and D6 in
   `specs/rp-225-research-python-readability/research.md`) and gave eligibility by the first matching reason.
7. For the 15 eligible files, searched for files that name them as a step, and read those lines.
