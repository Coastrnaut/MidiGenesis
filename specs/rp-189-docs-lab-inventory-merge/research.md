# Research decisions: RP-189

## D1. File list

- Decision: `git -c core.quotepath=false ls-files -- docs/lab ':(exclude)docs/lab/engineering/**' ':(exclude,icase)*holdout*'`
  on the walk commit.
- Rationale: tracked files only (untracked in-flight work of other agents is excluded); the pathspec exclusion never
  lists the holdout.
- Alternatives: `find` over the folder (rejected: walks untracked files and must be pruned by hand).

## D2. Registration and protected classes

- Decision: recompute repath.cpp's `registrationPaths()` rule: the six fixed paths, every tracked file whose name ends
  in `frozen.json`, and every tracked path named as a string (or as the first word of a string) inside such a file; plus
  the name-word rule `kRegistrationWords` (frozen.json, deviation-log, deviations.md, experiments-r6.md,
  multiplicity_registry, claim-table-rules). Then add a9 §2.1 Q3-Q15 as `frozen` (hash-pinned) and
  `process/documentation-modernization.md` as `parked`.
- Rationale: the code is the authority; a9 already lists the hash-pinned research files.
- Note: briefs quote "23 registration paths". The recomputation on the walk commit gives its own number, written in
  `registration-paths.txt`; any difference is reported, not forced.

## D3. Readers

- Decision: scan every tracked text file (holdout excluded; this feature's and RP-233's output folders excluded) for
  the full path, the path relative to `docs/lab/`, or the file name when unique among in-scope files. Code readers are
  files under `src/`, `tools/`, `tests/`, `scripts/`, `cmake/`, `.github/`; the rest are doc readers.
- Rationale: one pass; a lower bound for `../`-style links, which the map says.

## D4. Folder map outside `docs/lab/paper/`

Targets: T1 README, T2 manuscript, T3 technical-report, T4 assertionoutline, T5 experiments, T6 deviations, T7 sources,
T8 reviews, T9 candidate-studies, T10 findings-backlog, T11 songwriter-guide; R1-R8 the a9 §2.2 records.

| Folder or file | Owner | Target | Action | Basis |
|---|---|---|---|---|
| `paper/**` | research | a9 per file | a9 | a9 §3 |
| `round6/experiments-r6.md` | research | R1 | keep-protected | registration |
| `round6/round6-plan.md`, `prompts.md`, `power-recheck.md`, `experiments-path-map.md`, `inventory.md` | research | T5 | merge | experiment plan content |
| `round6/paper-code-mismatches.md` | research | T10 | merge | open findings |
| `round6/ledger*.json` | research | none | retire-after-X06 | work items |
| `round6/tools/**` | research | none | retire-after-X06 | Round 8 C++ port (B28) |
| `round6/e17-transition-variants/**` | research | T5 | merge (counts) | E17 material |
| `round7/study-draft.md` | research | T9 | merge | study proposal |
| `round7/**` other, `round8/**` | research | T8 | merge | dated readiness and review records |
| `research-review.md` | research | T8 | merge | PLAN §6.2 |
| `research-review-audit/rev01-*` | research | T7 | merge | PLAN §6.2 |
| `research-review-audit/rev02-fixes-*`, `rev08-toulmin.json` | research | T4 | merge | PLAN §6.2 |
| `research-review-audit/rulings-*` | research | T5 | merge | run decisions cited by deviations |
| `research-review-audit/x06-research-closeout-checklist.md` | research | T1 | merge | closeout record |
| `research-review-audit/**` other | research | T8 | merge | dated review records |
| top-level notes | research | PLAN §6.2 row | PLAN | PLAN §6.2 |
| `songs/`, `songs2/`, `ep-pilot/`, `prompt-kit/`, `cookbook/` | research | T11 | merge (prose); scripts and data retire | song examples and prompts |
| `params/`, `mg621-sentence/` | research | T3 | merge (prose); scripts and data retire | measured sweeps |
| `p1/` | research | T5 | merge (prose); script retires | pilot P1 |
| `process/documentation-modernization.md` | shared | parked | keep-protected | owner 18:19 |
| `process/cleanup-2026-12/**` | research | T8 | merge | RP-186 records |
| `process/` other | engineering | engineering | engineering decides | engineering plans |
| `macos.md`, `eng-support/**`, `cycles/**`, `reference/**`, `design/**`, `catalog/**`, `agents/**`, `promoted.json` | engineering | engineering | engineering decides | engineering-owned or tool-generated |
| `owner/**` | owner | owner | owner decides | owner notes |
| `README.md`, `.gitignore` | shared | engineering | keep | lab-wide index / infrastructure |

Rule for scripts and data in research folders: `.py` files retire after X06 (C++ port or no reader); data files whose
numbers are already quoted in a topic retire after X06; prose `.md` merges.

## D5. reviews.md items 21-22

- Item 22 (inputs outside the split map: `novelty-matrix.md`, `baseline.md`, `exp/x8-results.md`, `v2/*`): closed by
  this map, which gives each a target (a9: T3, T3, T3, and v2 per a9 §3.5).
- Item 21 (owner adds the RP-001 PDF): carried; waits on the owner; no target change.
- The one-line status edit in `reviews.md` §6 goes to the next consolidation wave (RP-223); this feature edits no
  document.

## D6. Output size

- Decision: one TSV row per file (about 1,400 rows), readers capped at five paths per row with counts.
