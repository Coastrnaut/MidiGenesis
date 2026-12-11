# RP-227: regex audit of research checkers and docs (inventory, replacement plan, hand-off)

Research draft, 2026-12-10 (EST). New files only: no script or doc was edited; not committed (the research lead
commits). No pattern text is copied anywhere in this folder: rows give file, line and kind, and research's own
replacements are described in words.

Owner basis (verbatim, PM relay, 2026-12-10 18:11 EST): "the repo needs to be easier to read and understand, it
shouldnt expect an understanding of regex to understand, it should only require english and basic programming skills"

## Files

| File | What it is |
|---|---|
| [python-sites.tsv](python-sites.tsv) | one row per call on the regex module in tracked `.py` under `scripts/experiments/` and `docs/lab/` |
| [doc-patterns.tsv](doc-patterns.tsv) | one row per doc line that asks a reader to type a pattern (docs/lab outside `docs/lab/engineering/`) |

## Counts at commit b5f1fae94

**Python.** 163 tracked `.py` files in the two folders; 46 of them use the regex module, with 451 call sites. Every
importing file also calls it (0 "import only" files). The allocation's "54 files" was an earlier count.

| Disposition | Files | Sites | Route |
|---|---:|---:|---|
| engineering-owned, `scripts/experiments` | 12 | 121 | MG-1170 (B14) through RP-226's findings (same 121 sites); checker parts MG-1166 (B15) |
| engineering-owned, `docs/lab/eng-support` | 10 | 109 | MG-1166 (B15) where the checker reads docs/lab, else engineering's MG-1099 map |
| port-list (Round 8 R8F33/R8F35/R8F36) | 17 | 169 | ported to C++ or retired by Round 8; not edited (largest: the round6 plan validator, 58 sites) |
| frozen, kept (record pins the bytes) | 5 | 37 | kept; described in words below |
| replace (research) | 2 | 16 | this feature, blocked (see plan below) |

**Docs.** 269 lines in 22 files ask a reader to type a pattern: 266 pass a test-selection pattern to the test runner,
2 use the text-search tool's extended option and 1 uses the Windows text-search tool.

| Disposition | Files | Lines | Route |
|---|---:|---:|---|
| replace (research living docs) | 2 | 244 | named commands from MG-1164 (B13); blocked until they exist |
| engineering-owned docs under docs/lab | 10 | 12 | MG-1164 (B13) |
| frozen kept (dated records) | 10 | 13 | kept: they record what was run that day |

The two research living docs are `docs/lab/round6/prompts.md` (243 lines: each Round 6 feature section tells its agent
to count its own tests by a pattern; the file has 7 code readers and sha256 references, and RP-189 merges it into T5)
and `docs/lab/paper/baseline.md` (1 line, row RQ20 of its table). CLAUDE.md's research section has the same kind of
command; RP-236 rewords it.

## Replacement plan for research-owned Python (blocked)

Both files are eligible in RP-225's census. Their edits wait for RP-225's blockers (this run's no-edit rule; then the T6
hash checks for b56 and the final coverage index for b104). Each replacement must give the same verdicts and output on
the planted inputs, run with `python -I` before and after.

**`agents-1210b/b56/verify_index_hashes.py`** (3 sites)

| Line | What the pattern does, in words | Plain replacement, in words | Planted pass | Planted fail |
|---|---|---|---|---|
| 92 | accepts a file name made of the bundle name, the word "part", a dash and one or more digits, and returns the number | check the fixed prefix with "starts with", take the rest, require it to be non-empty and all digits, convert to a number | a part file numbered 3 | a part file whose suffix has a letter |
| 93 | accepts exactly 64 lower-case hexadecimal characters | require length 64 and every character in the set 0-9 and a-f | a real sha256 in lower case | the same hash with one upper-case letter, or 63 characters |
| 162 | splits one manifest line into five fields: "whole" or "part", a 64-character hash (either case), a file name with no spaces, a byte count, and the word "bytes" | split on single spaces into exactly five parts; check the first word, the hash as above but either case, the name non-empty, the count all digits, the last word "bytes" | a well-formed "whole" line | a line with a missing count or a sixth field |

**`agents-1210b/b104-make-tsv.py`** (13 sites)

| Line | What the pattern does, in words | Plain replacement, in words | Planted pass | Planted fail |
|---|---|---|---|---|
| 47 | squeezes every run of spaces, tabs and newlines into one space | split on whitespace and join with single spaces | text with double spaces | (no fail case: output compared) |
| 55 | finds "owner" or "Owner" at a word start (only the first letter may be upper case) | split into words (treating punctuation as a break) and check whether any word starts with "owner" or "Owner" exactly | a line with "Owner approved" | a line with "coowner" only |
| 114 | reads one table row of the R19 plan: an id, a lane letter A-E, a title and four more cells | check the row starts with the bar and "R19-", split on the bar character, trim cells, check the count and the lane letter | a real R19 row | a row with lane F |
| 121 | removes cost notes that start with a dollar sign | split into words and drop words that start with a dollar sign | "03 $5" | (output compared) |
| 123 | finds two-digit row numbers and ranges such as 03-07 (dash or en dash), not preceded by a digit or the letter H | walk the words, keep tokens that are two digits or two digits, dash, two digits; skip tokens starting with H | "03-05, 07" | "H1-H3" yields none |
| 126 | finds H plus one digit, optionally followed by a dash and one more digit (H1-3); "H1-H3" gives H1 and H3 separately | walk the text, at each H followed by a digit take that digit, and if a dash and a digit follow, take the range | "H1-H3" | "03" yields none |
| 137 | reads a two-cell table row whose first cell is two digits | split on the bar, trim, check two cells and the first all digits of length 2 | "| 04 | text |" | "| 4 | text |" |
| 246 | keeps register rows whose id is O, L, E or R, a dash and two digits | split on the bar, take the first cell, check its first letter, the dash and two digits | "| O-01 |" | "| X-01 |" |
| 251 | reads a gate tag in brackets at the end of the stop cell (F, P, M, A or opt, optionally followed by ", P") | check the cell ends with a closing bracket, take the text inside the last brackets, check it is one of the six allowed values | "... (F, P)" | "... (Q)" |
| 252 | takes the text after "blocked on" or "depends on" up to a semicolon or bracket | find either phrase with "find", take the rest, cut at the first semicolon or opening bracket | "blocked on O-02; x" | text without either phrase |
| 254 | lists ids such as O-01 or ranges O-01..O-04 | split into words, keep tokens that pass the id check of line 246, alone or joined by two dots | "O-01..O-03" | "Q-01" |
| 271 | removes every bracketed aside | walk the text and drop characters between an opening and closing bracket, with the space before | "text (note)" | (output compared) |
| 290 | finds "owner" or "Owner" (optionally with an apostrophe s) followed by a space and then a year starting with 20 and a dash, or one of ten word starts (approv, decision, chose, words, confirm, direct, ruling, authori, OK, cap) | find each "owner"/"Owner" (exact case rule as line 55), skip an apostrophe s, require one space, then check the next text starts with "20", two digits and a dash, or with one of the ten listed starts, case as written | "owner approved" | "owner said" |

For b104, the full check is: rerun the script and compare `b104-coverage-rows.tsv` byte for byte before and after.

## Frozen, kept (5 files, 37 sites)

These scripts' records cite their sha256, so they are not edited. In words: `b41/t2_runlog.py` (21 sites) reads run-log
lines of study T2 by their fixed field labels; `b45/rr_samples.py` (8) reads RR song file names and log lines;
`b52/sweep.py` (6) reads sweep settings from file names; `b31/paired_analysis.py` (1) and `b64/draw_codes.py` (1) each
check one id format. If any of them is run again after X06, the replacement is a new script under a new record.

## Hand-off to engineering

| Route | What | Files | Rows |
|---|---|---:|---:|
| MG-1170 (B14) via RP-226 | `scripts/experiments` regex sites | 12 | 121 |
| MG-1166 (B15) | `docs/lab/eng-support` checkers (those reading docs/lab first) | 10 | 109 |
| MG-1164 (B13) | named test commands to replace typed patterns: engineering docs 12 lines in 10 files; research docs 244 lines in 2 files wait for them | 12 | 256 |
| Round 8 port list | no action beyond the port | 17 | 169 |

The most useful single change is one named command for "the governance and docs tests" (B13's example): it covers the
command research docs, CLAUDE.md and briefs repeat most often.

## Method (in words)

Throwaway read-only scripts in a scratch folder (never committed), run with `python -I` at commit b5f1fae94:

1. **Python.** Listed tracked `.py` files under `scripts/experiments/` and `docs/lab/` (no path containing "holdout").
   Parsed each into Python's syntax tree, collected the names under which the regex module is imported, and listed
   every call on those names with its line and the function called. Files that import without calling would get an
   "import only" row (there were none). Dispositions follow RP-225's census for docs/lab files; `scripts/experiments`
   is engineering-owned.
2. **Docs.** Listed tracked `.md` files under `docs/lab` outside `docs/lab/engineering/` (no "holdout" path; the
   run-rulings file not read). Flagged a line when it names the test runner together with its select, exclude or label
   option; the text-search tool with its extended, Perl or explicit-pattern option (fixed-string searches skipped); or
   the tools rg, egrep, findstr or Select-String. Owner and class come from RP-189's inventory; dated records are kept.
3. The doc scan is a lower bound: prose that describes a pattern without a command is not flagged.
