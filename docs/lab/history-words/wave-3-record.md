# RP-233 wave 3: round words in live research docs

Research writer, 2026-12-11 (EST), worktree `research/paper` at 4e0797f13, not committed. Word list:
[research-terms.txt](research-terms.txt); allow-list: [research-allow-list.tsv](research-allow-list.tsv). Earlier waves:
[wave-1-record.md](wave-1-record.md), [wave-2-record.md](wave-2-record.md).

Owner basis (2026-12-10, verbatim): 18:14 "its needs to remove all mentions of rounds and things from tests and source
code and documentation. we dont work in rounds anymore, its just current engineering work and the feature backlog";
18:15 "All live files; frozen kept".

## How files were chosen

Same rules as waves 1 and 2. Live reader-facing research docs under `docs/lab` that hold at least one of the words,
minus: `docs/lab/engineering/`, `docs/lab/owner/` and the ADR folder; allow-list entries; paths in
`tools/ledger/repath.cpp`; any file, or any file in a folder, whose path is found by a plain text search in `src/`,
`tools/`, `scripts/`, `tests/`, `cmake/` or `CMakeLists.txt`; files with `<!--count:` or `<!--status:` markers;
generated, frozen, registered, hash-pinned or pre-registered files; dated records; and every file changed in waves 1
and 2. Every link target, path, file name, branch name, id (MG-, RP-, R6-, OD-R8-, FB-, REV-, E-numbers), date, commit
and quotation is unchanged. Each change stays inside its line, so line counts and the line numbers cited elsewhere still
match; table rows keep their number of cells.

The three files chosen have no code reader. `docs/lab/paper` itself is named in code only as a citation prefix and as a
folder that the evidence tools refuse to write into, as in waves 1 and 2, which edited files there. RP-195's rules for
`findings-backlog.md` hold: every FB id is unchanged and the 22 "First raised in" lines are still 22. In all three
files, sections headed "Merged from ..." state that their text was moved unchanged, and dated update sections (10, 11
and 12 of the findings backlog) are dated blocks, so neither was edited.

Name mapping used: "Round 8" -> "reengineering backlog" or "engineering master plan"; "Round 7" -> "the platform and
tooling work"; "Round 6" -> "the experiment work"; "Round 5" (MG-612..643, no accepted plain name) -> the id range
"MG-612..643"; "Round 5-6" -> "MG-612 onward"; "Round 6" as a placement cell -> "MG-644 onward".

## Changed files (3 files, 58 lines)

| File | Lines | Before -> after |
|---|---:|---|
| docs/lab/paper/findings-backlog.md | 49 | 22 lines "First raised in: Round 8 plan." -> "First raised in: engineering master plan." (lines 88-353); line 49 "an open id first raised in Round 6)" -> "an open id first raised during the experiment work)"; line 285 "N4 called it a Round 8 item" -> "N4 placed it in the reengineering backlog"; line 363 "(first raised in Round 6, pending;" -> "(first raised during the experiment work, pending;"; line 386 "deferred by the PM to Round 7 (queue:158-159); no Round 7 row and no backlog row." -> "deferred by the PM to the platform and tooling work (queue:158-159); no row there and no backlog row."; line 407 "Deferred by the PM to Round 7;" -> "Deferred by the PM to the platform and tooling work;"; closed-findings table (lines 531-553, 22 rows), placement cell "Round 5" -> "MG-612..643", "Round 5-6" -> "MG-612 onward", "Round 6" -> "MG-644 onward"; FB-059 "Round 5 code merged but not gated" -> "MG-612..643 code merged but not gated" and "Round 5 recorded 32/32" -> "MG-612..643 recorded 32/32" |
| docs/lab/paper/reviews.md | 8 | line 33 "Round 8 reengineering (G6)" -> "reengineering backlog (G6)"; line 52 "study items placed in Round 8" -> "study items placed in the reengineering backlog"; line 69 "the Round 6/7 migration" -> "the migration for the experiments and the platform and tooling work"; line 236 "Round 8 handoff 55b47fcd7" -> "reengineering handoff 55b47fcd7"; line 241 "Deferred to Round 8:" -> "Deferred to the reengineering backlog:"; line 268 "the Round 8 oracle work" -> "the oracle work in the reengineering backlog"; lines 393 and 499 "the older / superseded Round 8" -> "the older / superseded engineering master" (next line continues "plan text" / "plan wording") |
| docs/lab/paper/technical-report.md | 1 | line 40 "OD-R8-N: owner decision N of the Round 8 plan." -> "OD-R8-N: owner decision N of the engineering master plan." |
| **Total** | **58** | |

## Round words left in the changed files

| File | Reason |
|---|---|
| docs/lab/paper/findings-backlog.md | paths and file names (`round8/integ`, `round8-plan.md`, "no round8-plan row", `../round6/...`, `../round7/...`, `rev10-round8-handoff.md`, `tests/repo_check/r6-281/...`); the test name `research.r7_runner_slim`; ids (R6-242, OD-R8-8); rules R5 and R7 of R1-R7 (another meaning); "round trip" (another meaning); the owner quotation "Defer past Round 6" (line 417); dated update sections 10-12 and the section merged from `handoff.md` (moved unchanged) |
| docs/lab/paper/reviews.md | file names (`rev10-round8-handoff.md`, `docs/lab/round7/...`); the `r6:` marker name; review and red-team rounds (another meaning, lines 213, 510); "stale Round 5 header" (line 470, describes the wording a finding was about); "its Round 2 section" (line 528, a section name in another file); the four sections merged unchanged from `clean.md`, `final-audit.md`, `manuscript-node-audit.md`, `v2/factcheck-brief.md` and `v2/redteam-brief.md` |
| docs/lab/paper/technical-report.md | the one allowed glossary line (line 31, RP-195); ids (R6-NNN, R6-242, OD-R8-1, OD-R8-N); the "round-level" statistic and rule RL-1 (frozen rule name); debate rounds, "multi-round loop" and literature "review rounds" (another meaning); "rounds to 11" (rounding); paths (`docs/lab/engineering/rounds/round6/...`, `docs/lab/round6/...`, `docs/round3/...`, `round2-comparative-tuning.md`); the archived section name 'Round 2' (line 1974); a quoted commit subject (line 2454); the sections merged unchanged from `mg621-sentence/README.md`, `baseline.md` and `v2/regrade-worksheet.md` |

## Skipped files

| File | Reason |
|---|---|
| docs/lab/paper/v2/* (equivalence-checklist.md, rp031-report.md, sections-5-7-draft.md, placeholders.md and the rest) | the folder path `docs/lab/paper/v2` is found in `tests/r6/process/repath.cmake`; several files are also pre-registered or hash-pinned |
| docs/lab/eng-support/bug-audit/* | the folder path is found in `tools/ledger/round.cpp`; `summary.md` is also named in tools and scripts |
| docs/lab/round6/power-recheck.md and the rest of docs/lab/round6/ | the folder is read whole by code (`tools/repo_check/checks/round6_migration.cpp`, `tests/r6/paper/verdicts/verdict_common.cmake`) |
| docs/lab/process/scripts-consolidation-plan.md | path found in `tools/repo_check/checks/no_python_tooling.cpp` and others |
| docs/lab/paper/assertionoutline.md | path found in `src/analysis/metric_registry.cpp` |
| docs/lab/paper/counterarguments.md, redteam-register.md | generated by `tools/integrate.py`; mostly literature review rounds |
| docs/lab/paper/adversarial-review.md | dated review record (2026-12-03) |
| docs/lab/eng-support/cli-scriptability.md | generated by `docs/lab/eng-support/tools/rp169_report.py` |
| docs/lab/eng-support/opportunities.md, opportunities-a.md .. -d.md, python-check-profile.md, redteam-verification.md | dated studies and a running verification record (2026-12-03 to 05); RP-195 also lists opportunities.md as engineering-owned |
| docs/lab/eng-support/tools/*.py, docs/lab/paper/exp/*.py, docs/lab/paper/tools/*.py and other lab scripts | code, not reader-facing docs (research Python is a later change; `paper/exp/*.py` are hash-pinned) |
| every file listed as skipped in waves 1 and 2 | same reasons as recorded there |

No further live reader-facing research doc outside these lists was found holding a round word, so this wave has 3
files rather than the cap of 12.

Not run: no build, ctest or checker (doc-only writer). The governance/docs checks are owed through the build token before
these edits are merged. This record itself holds round words and needs an allow-list row; the allow-list was not edited
here. Row text to append to `research-allow-list.tsv` (tab-separated):

```
file	docs/lab/history-words/wave-3-record.md	this-inventory
```
