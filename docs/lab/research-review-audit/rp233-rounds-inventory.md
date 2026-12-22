# RP-233: naming inventory for research-owned docs/lab (refresh, 2026-12-22)

Inventory only. Nothing was renamed, reworded, moved or deleted, and the ledger was not edited. This refreshes the
2026-12-10 walk in [rp-233/README.md](rp-233/README.md) on today's tree, after the three wording waves recorded in
`docs/lab/history-words/`.

- Walk commit: `9c3a055034` (research/paper), tree read as checked out (clean).
- Scope: tracked files under `docs/lab`, leaving out `docs/lab/engineering/**`, `docs/lab/owner/**` and every path whose
  name contains holdout, steer, codex-wave or codex-exchange (any case). The list was filtered before any file was read.
- Words: the 27 whole words of `docs/lab/history-words/research-terms.txt` (`round`, `rounds`, `round0`..`round20`,
  `r5`..`r8`), any case. "Whole word" means not joined to letters, digits or underscores, so `Round 7`, `round6/` and
  `R6-230` match and `around` or `r6_stats` do not.
- Data: [rp233-rounds-inventory.tsv](rp233-rounds-inventory.tsv), 1,968 rows. Columns: `path`, `kind` (`path` or
  `text`), `lines` (line ranges, for example `12,40-42`; `-` for a path row), `terms`, `class`, `reason`, `proposed`.
  There is one row per matching path, and one row per (file, class, reason, proposed wording) group of text lines.

## Recount (Git Bash, repository root)

```sh
T=docs/lab/history-words/research-terms.txt
git ls-files -- docs/lab | grep -v -i -E 'holdout|steer|codex-wave|codex-exchange|^docs/lab/(owner|engineering)/' > scope.txt
wc -l < scope.txt                                   # 3039 files in scope
grep -i -w -F -f $T scope.txt | wc -l               # 221 paths with a matching word
tr '\n' '\0' < scope.txt | xargs -0 git grep -n -I -i -w -F -f $T HEAD -- | wc -l   # 60554 matching lines
```

The file list is filtered with `grep -v` because, in this checkout, the pathspec `':(exclude,icase)*steer*'` did not
drop every such path under `docs/lab`. Filtering the list first is the reliable way.

## Classes

The first rule that applies sets the class. A file-level rule covers every line of that file.

**frozen** (stays as it is; the path does not move and the text is not reworded):

1. `registration`: on the registration list in `tools/ledger/repath.cpp` (`round6/experiments-r6.md`,
   `paper/deviations.md`, `paper/v2/deviation-log.md`).
2. `never-edit file`: a file the research agent rules forbid editing (`*frozen.json`, `multiplicity_registry.json`,
   `experiments-r6.md`, `claim-table-rules.md`, `v2/decision-rules.md`, `preregistration.json`, `freeze.py`,
   `deviations.md`, `deviation-log.md`, any `ledger.json`).
3. Named in a tracked `*frozen.json` (no file in scope hit this beyond rules 1-2).
4. `MG-1099 gated disposition R03/R08/R09`: the gated MG-1099 disposition list
   (`specs/1099-mg-1099-documentation-consolidation-below-40-docs/disposition-list.tsv`) says "keep untouched
   (protected)" as registration, record-evidence or pinned-run-input. This covers all of `docs/lab/round6/`,
   `eng-support/r5-traceability.md`, `round7/plan-v3-review.md`, `round7/residual-python-baseline.md` and
   `round8/oracle-independence.md`.
5. `idea inventory`: `docs/lab/idea-inventory/**`, pinned at f91f77541; its rows point at `path:line@blob`, so renaming
   its slice folders or rewording its quoted rows would break those links.
6. Rows from `research-allow-list.tsv`: `dated-record`, `hash-pin`, `parked` (file and folder rows).
7. `dated-record`: under `research-review-audit/`, `round7/`, `round8/`, `process/cleanup-2026-12/` or a wording-wave
   record, or a file name containing a date.

**history** (kept on purpose; the word is not a work cycle, or the line quotes a frozen name):

8. Literature review rounds: `paper/evidence/**`, `paper/archive/**`, and the paper's literature data files
   (`sources.json`, `search-log*.jsonl`, `evidence-register.json`, `redteam-register.*`, `counterarguments.md`,
   `screening.csv`, `claim-evidence-matrix.csv`, `assertionoutline.md`). Here "round" means a literature review pass
   (owner, 2026-12-10 18:22: keep them, allow-listed).
9. `MG-1099 R27 research-history`: files MG-1099 marks to retire, not reword.
10. The wording check's own word lists and allow-lists (`history-words/*.tsv`, `*.txt`).
11. Per line in any other file: the line holds only allow-listed names (kept paths, "review round", `round-level`,
    `--rounds`), other meanings (`round(`, round trip, round-robin, rounding, the `"rounds"` option key, "N rounds of
    feedback" and the like), identifiers (`R6-NNN`, `OD-R8-N`, `MAC-R8-NNN`, rule names R5-R8), or paths of frozen
    research files.

**live** (to change in RP-234 or RP-235):

12. `path in text: engineering path`: the only round words are inside engineering paths or test names (for example
    `tests/r6/...`, `docs/lab/engineering/rounds/round6/...`). These follow engineering's renames
    (`history-words/engineering-path-map.tsv`) and are not reworded by hand.
13. `path in text: research path`: a research path that is not frozen. It follows any RP-234 rename.
14. `planning wording`: everything else. The `proposed` column gives the replacement wording used in the wording waves:
    Round 3 -> the Studio 2.0 work (MG-302..581); Round 4 -> the AI-first work; Round 5 -> MG-612..643; Round 6 -> the
    experiment work; Round 7 -> the platform and tooling work; Round 8 -> the reengineering backlog; a bare "round" ->
    current engineering work or the feature backlog (or "batch" or "gate", whichever the sentence means).

## Counts

| Class | Lines | Files |
|---|---:|---:|
| frozen | 44,016 | 1,098 |
| history | 15,712 | 408 |
| live | 826 | 122 |
| **all** | **60,554** | **1,572** |

| Reason | Lines |
|---|---:|
| frozen: dated-record (idea inventory 24k, research-review-audit, round7/8, cleanup) | 32,758 |
| frozen: MG-1099 R08 record-evidence | 8,274 |
| frozen: MG-1099 R09 pinned-run-input | 2,025 |
| frozen: never-edit file | 530 |
| frozen: registration | 385 |
| frozen: hash-pin / parked | 44 |
| history: literature review or search rounds | 12,357 |
| history: MG-1099 R27 research-history | 1,426 |
| history: identifiers | 1,366 |
| history: check word lists, wave records | 323 |
| history: other meanings, kept names, frozen paths quoted | 240 |
| live: planning wording | 623 |
| live: engineering path in text | 127 |
| live: research path in text | 76 |

Live by top folder: `paper/` 280 lines, `macos.md` 184, `reference/` 152, `eng-support/` 102, `process/` 37,
`agents/` 20, `design/` 15, the rest under 10 each. Research Python: 94 live lines in 15 files (mostly
`eng-support/tools/` and `paper/tools/`). Proposed wordings for the 623 planning lines: "current engineering work /
the feature backlog" 486, the experiment work 61, MG-612..643 28, the platform and tooling work 26, the reengineering
backlog 16, Studio 2.0 4, AI-first 2.

Largest live files (planning lines / path-in-text lines): `macos.md` 137/47, `reference/metrics/metric-catalog.md`
40/0, `paper/technical-report.md` 28/6, `eng-support/tools/rp169_report.py` 31/1, `eng-support/bug-audit/summary.md`
30/0, `paper/mgchart-manuscript.md` 16/11, `paper/reviews.md` 22/3, `reference/cli/command-catalog.md` 0/23,
`paper/v2/equivalence-checklist.md` 4/15, `process/stale-script-refs-rp181.md` 4/15, `paper/findings-backlog.md` 8/9.

## Paths

221 paths carry a round word. **None is live** under these rules:

- 118 history: `paper/evidence/literature/.../review-roundNN-*` (literature review passes); they stay.
- 103 frozen: `round6/**` (MG-1099 protected, 59), dated records in `research-review-audit/`, `round7/`, `round8/`
  (43, including the 15 idea-inventory slice files), `experiments-r6.md` (registration) and `round6/ledger.json`.

The `proposed` column still gives a purpose name for each frozen path, for RP-234 and RP-237 to use if the owner or
engineering lifts a hold: `round6/` -> `experiments-plan/` (`round6-plan.md` -> `plan.md`, `tools/r6_*` ->
`tools/plan_*`, `paper-code-mismatches.md` -> `paper/`), `round7/` -> `freeze-readiness/`, `round8/` ->
`oracle-reviews/`, `eng-support/r5-traceability.md` -> `evidence-pipeline-traceability.md`, `research-review-audit/r8-*`
-> `reengineering-*`, `r7-*` -> `platform-tooling-*`, and the idea-inventory slices `a-round8-round7` ->
`a-reengineering-platform`, `d-round6-docs` -> `d-experiment-docs`, `e-round6-tools` -> `e-experiment-tools`.
`experiments-r6.md`, `round6/ledger.json` and the literature files stay under any plan.

## Points for the reviewer

- **RP-234 has no live path to rename today.** Every round-named research path is protected by a gated record
  (MG-1099, repath.cpp) or is a dated or literature record. Under CLAUDE.md's working rule (decision 97: history lives
  in Git, readers are updated with every move), engineering or the owner may decide that the MG-1099 "keep untouched"
  holds no longer apply to path names. That decision belongs to them, not to this inventory.
- **MG-1099 R05 ("paper", keep untouched) was not used as a text freeze.** The three wording waves already reworded
  paper files after MG-1099, under the owner's "All live files; frozen kept". If R05 is read strictly, the 280 live
  `paper/` lines move to frozen.
- **`macos.md`** (184 live lines) is the Mac channel. Most matches are dated log entries ("this round", "fix round",
  "Round 8 integration line"). Engineering owns its wording, and dated entries may be better treated as dated blocks.
- **Code readers.** `paper/v2/` is read by `tests/r6/process/repath.cmake`, and `eng-support/bug-audit/` by
  `tools/ledger/round.cpp`. Wave 3 skipped those files, and rewording them needs engineering's check first.
- **Heuristic limits.** Line classes come from a pattern-based classifier (allow-list names, other-meaning phrases,
  identifier shapes, path shapes). It does not detect owner quotations: a quoted owner sentence that uses "Round 6" shows
  as live, but it must be kept verbatim. RP-235 should read each live line before rewording it. Numeric counts of
  literature rounds ("two to three rounds") are classed as other meaning, which may miss a few planning uses.
- Compared with the 2026-12-10 walk (17,205 live rows): most of the drop comes from the wording waves, from adding the
  MG-1099 protections and the idea inventory as frozen, and from treating the paper's literature data files as
  review rounds. The scope also grew, because the idea inventory was added after 12-10.

## Not done

- No allow-list edit. `history-words/research-allow-list.tsv` would need rows for the MG-1099-protected files, the idea
  inventory, the literature data files, this file and its TSV. Those rows go to the allow-list owner.
- No governance or docs check was run (this is a doc-only change). Engineering's B25/B27 reading of the reasons used here is
  still open.
- The generating script stays outside the repository (agent rule). The recount above reproduces the totals. The
  per-line classes are reproducible only with that script and are open to review.
