# RP-233: rounds inventory and allow-list for docs/lab

Research draft, 2026-12-10 (EST). Planning and inventory only: nothing was renamed, reworded, moved or deleted.
Walk commit `23c675bff2ca2ea24a11fde3973211ce7db58757` (research/paper), the same commit as the RP-189 file walk
([../rp-189/inventory.tsv](../rp-189/inventory.tsv)). No path containing the holdout folder name was listed, opened or
searched (every command below excludes it). `rulings-2026-12-10.md` was not read: its matches were taken as line number
and matched word only, and classified by the file rule.

## Why

Owner, 2026-12-10, PM relay (verbatim):

- 18:14 EST: "its needs to remove all mentions of rounds and things from tests and source code and documentation. we
  dont work in rounds anymore, its just current engineering work and the feature backlog, that is a big part of the
  refactor and simplification"
- 18:15 EST: "All live files; frozen kept (Rec.)"
- 18:22 EST: "Keep them, allow-listed (Rec.)" (the literature review-round files and the repath-protected
  `docs/lab/round6` files)
- 18:11 EST: "we need to make sure we have captured all the refacotinrg and simplification requirements for the code and
  documentation. the repo needs to be easier to read and understand, it shouldnt expect an understanding of regex to
  understand, it should only require english and basic programming skills"

This list tells the later features (RP-234 renames, RP-195/RP-235 rewording, RP-237 history area) and engineering's
check (B25/B27) which uses of "round" must change and which stay.

## Files here

| File | What it is |
|---|---|
| [terms.txt](terms.txt) | the 27 words searched for, one per line |
| inventory.tsv (not in git: kept at out/rp-233/inventory.tsv, see "Full inventory file" below) | one row per (file, line, word) match and per path match: `path line kind term class reason` |
| [allow-list.tsv](allow-list.tsv) | what may keep a round word: `kind value reason` (format: `specs/rp-233-remove-rounds-1-inventory/contracts/allow-list.md`) |

## What counts as a match

A match is one of the words in `terms.txt` (`round`, `rounds`, `round0` to `round20`, `r5`, `r6`, `r7`, `r8`) standing
as a whole word, in any upper or lower case. "Whole word" means the word is not joined to other letters, digits or
underscores. So `Round 6`, `round6/`, `R6-230` and `review-round15` match; `around`, `background` and `r6_stats` do not.

## Recount (one line, Git Bash, from the repository root)

```sh
C=23c675bff2ca2ea24a11fde3973211ce7db58757; T=docs/lab/research-review-audit/rp-233/terms.txt; git grep -n -I -i -w -F -f $T $C -- docs/lab ':(exclude)docs/lab/engineering/**' ':(exclude,icase)*holdout*' ':(exclude)docs/lab/research-review-audit/rp-189/**' ':(exclude)docs/lab/research-review-audit/rp-233/**' | wc -l; git ls-files -- docs/lab ':(exclude)docs/lab/engineering/**' ':(exclude,icase)*holdout*' | grep -i -w -F -f $T | wc -l
```

It prints **31,387** (lines with a match) and **201** (paths with a match) on the walk commit. In words: "search the
tracked text under docs/lab, leaving out the engineering folder, the holdout and these two inventory folders, for the
fixed words in terms.txt as whole words in any case; count the lines; then count the tracked file paths containing those
words". The first count reads the walk commit `C`; set `C=HEAD` for today's tree. The second count reads the checked-out
tree (201 on the walk commit; it rises as new files are added). Replacing `wc -l` with `-l` in the first command gives **878**
files.

Names joined with underscores (`r6_`, `r7_`, `r8_`, `round6_`, `round7_`, `round8_`) are not whole words. For
information only: 2,152 lines in 121 files contain them (`git grep -c -I -i -F -e r6_ -e r7_ -e r8_ -e round6_ -e round7_ -e round8_ $C -- <same paths>`).
Most are test or tool names (for example `governance.r6_citations_recount`) that engineering renames; the docs follow
the new names when they land.

## Comparison with the allocation baseline

The allocation row gave 285 paths, 925 files / 32,822 lines of text, 129 Python files / 2,915 lines. This walk finds
201 paths, 878 files / 31,387 lines, 64 Python files / 2,191 lines. The baseline's method is not recorded in the row;
the differences fit a looser match (substrings such as `r6_`, which add 2,152 lines here, and other folders' Python,
for example `scripts/experiments/`, which is engineering's B27 scope). The words and command above are the record from
now on.

## Classes and reasons

Each match is `live` (to change later), `kept` (stays, with a reason) or `other-meaning` (not a work round). The first
rule in this list that applies gives the reason:

1. `registration`: the file is on the registration list of `tools/ledger/repath.cpp` (here `round6/experiments-r6.md`,
   `paper/deviations.md`, `paper/v2/deviation-log.md`).
2. `frozen-json-named`: the file is named inside a tracked `*frozen.json` (none in this scope beyond rule 1).
3. `hash-pin`: the file is frozen or pinned by sha256 (a9 §2.1 Q3-Q15; this also covers "paper pin").
4. `deviations`: a deviations file (all already caught by rule 1).
5. `this-inventory`: the RP-189 and RP-233 outputs.
6. `parked`: the parked documentation-system record `process/documentation-modernization.md` (owner 18:19).
7. `dated-record`: a dated review, audit, ruling or readiness record (RP-189 class dated-record, and every file under
   `research-review-audit/`, `round7/`, `round8/`, `process/cleanup-2026-12/`). These are not reworded: they record
   what was true when written.
8. `literature-review-round`: files under `paper/evidence/literature/` and `paper/archive/`, and any line saying "review
   round", "review-round" or "rereview" (a literature review pass, not a work round; owner 18:22).
9. `gated-spec` (paths only): the full path appears in a gated MG spec folder (`specs/NNN-mg-*`), so moving it would
   make a gated record point nowhere.
10. `frozen-name`: the word is part of a kept path's name quoted in live text (for example `round6/experiments-r6.md`).
11. `python-round` (other-meaning): a Python line using `round(`.
12. `english-round` (other-meaning): "round trip", "round-trip", "round-robin", "round robin", "round number", "round
    up", "round down", "rounded".
13. Otherwise `live`.

## Counts on the walk commit

| Class / reason | Rows |
|---|---:|
| kept: literature-review-round | 12,452 |
| kept: dated-record | 6,325 |
| kept: registration | 420 |
| kept: frozen-name | 306 |
| kept: hash-pin | 86 |
| kept: gated-spec | 9 |
| kept: parked | 6 |
| other-meaning: english-round | 131 |
| other-meaning: python-round | 35 |
| **live** | **17,205** |
| **all rows** | **36,975** (36,773 text rows on 31,387 lines, 202 path rows on 201 paths) |

Live text: 15,518 lines in 213 files; live paths: 48. By owner (RP-189 owner column): research 14,830 live rows in 122
files; engineering-owned files under docs/lab (eng-support, reference, process, agents, design) 2,368 rows in 90 files;
owner notes 2 rows in 1 file; shared 5 rows in 1 file (`docs/lab/README.md`). Research Python: 36 files with 2,058
live lines (mostly `round6/tools/`, which the C++ port replaces).

Live rows by top folder: `round6/` 11,290 rows in 54 files (the plan, prompts, tools and E17 variants), `paper/` 3,457
in 47, `eng-support/` 1,848 in 37, `reference/` 300 in 38, top-level notes 133 in 10, `process/` 65 in 5, `agents/` 62
in 8, the rest under 20 each. Live paths: 26 in `round6/e17-transition-variants/`, 19 in `round6/tools/`,
`round6/power-recheck.md`, `round6/ledger.json` and one `agents/steering/` file; the other `round6/` paths are kept
(registration or gated-spec).

**Literature review-round files**: 261 files carry `literature-review-round` rows; 116 of them have the term in the file
path (`review-roundNN-*`). The brief quoted 194 such files from a source this feature did not read; the difference is
reported, not forced (194 may count a different subset, for example the files of `paper/evidence/literature/` alone).

## Allow-list coverage

`allow-list.tsv` holds 8 folder entries, 21 file entries and 18 name entries. Checks done when it was written (each
live row's path compared with every file and folder entry; each kept row checked for an entry of its reason):

- live rows covered by a file or folder entry: **0**
- kept rows with no entry: **0** (dated-record, registration, hash-pin, parked and literature files by file or folder
  entries; the 9 gated-spec paths by name entries holding the full path, so their text is still checked; frozen-name and
  literature lines in live files by name entries)
- other-meaning rows need no entry; the two rules (`round(` in Python, the English phrases) are stated for B27 in the
  contract.

A `name` entry means "this exact string may appear anywhere"; B27 should remove name entries from a line or path before
looking for round words. `file` and `folder` entries mean the whole file may keep round words.

## Hand-over

- RP-234 (renames by purpose): the 48 live paths and every reader (RP-189 reader columns). The 9 gated-spec paths and
  `round6/experiments-r6.md` stay put.
- RP-195 / RP-235 (rewording): the live text rows, research-owned first; engineering-owned docs/lab files (90) go to
  engineering's own change.
- RP-237 (history area): the kept files are the candidates; registration, gated-spec and hash-pinned ones cannot move.
- Engineering B25/B27: read `allow-list.tsv` as specified in the contract; tell research if the format must change.

## Full inventory file

The 36,975-row inventory.tsv (about 2.7 MB) is kept outside git in out/rp-233/inventory.tsv, sha256 381b6bba98cdedd1f406395e4181d92b31e73ab6e54b89f2ee2ac9364b9884e2, made at walk commit 23c675bff. The recount command above regenerates it.
