# Implementation Plan: docs/lab inventory and merge plan toward fewer than 40 documents (RP-189)

**Branch**: `research/paper` (worktree, no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-189-docs-lab-inventory-merge/spec.md`

## Summary

One walk of the tracked files under `docs/lab/` outside `docs/lab/engineering/` (holdout excluded) produces an
inventory table: owner, class, protected reason, readers, target and action for every file. `docs/lab/paper/` takes
a9's per-file targets; the research top-level notes and `research-review-audit/` take the PLAN §6.2 rows; every other
folder gets a folder map rule written here (research.md D4). The registration list is recomputed read-only from the rule
in `tools/ledger/repath.cpp`. A map document states the honest counts (files, `.md` pages, protected), the 19 research
files after the cut, the < 40 total, the parked records and the reviews.md items 21-22 dispositions. RP-233 reuses the
same file list and class column. Nothing is moved, renamed, deleted or edited.

## Technical Context

**Language/Version**: Markdown and tab-separated text outputs. The walk uses read-only git queries (`git ls-files`,
`git show`, `git grep`) and a throw-away helper script kept outside the repository (scratchpad, not committed; no new
Python enters the repository, owner 12-07 all-C++ rule and RP-225). Every rule the helper applies is written in plain
English in the map (FR-013), so any reader can re-check a row by hand.
**Primary Dependencies**: git; `tools/ledger/repath.cpp` (read only, its rule restated in research.md D2); a9 map
(549c5d1ad); PLAN §6.2.
**Storage**: `docs/lab/research-review-audit/rp-189/` (inventory TSV, registration list, map) and this spec folder.
**Testing**: quickstart.md recounts (row count vs listing, protected-in-merge intersection = 0, `git status` clean outside
the two output folders).
**Target Platform**: Windows 11 research worktree (Git Bash).
**Project Type**: research inventory and plan document.
**Performance Goals**: none.
**Constraints**: holdout never listed, opened or searched (pathspec exclusion on every git command); no edits to frozen
or registration-listed files, `src/`, `tests/`, `tools/`, `scripts/`, CMake or MG specs; no build, binary, build token,
ctest, provider call or money; no rulings-2026-12-10.md or run output read; `.specify/feature.json` untouched.
**Scale/Scope**: 1,401 tracked files (711 `.md`) at the walk commit (recounted in the inventory header).

## Constitution Check

- I (native toolchains): no build or platform change. PASS.
- II (offline, deterministic core): no product change; no network. PASS.
- V (evidence-backed delivery): every count is reproducible from a documented git command on a named commit. PASS.
- VI (honest quality, no unsupported claims): reader counts are stated as lower bounds; a9 open questions are not decided
  here; engineering's share is quoted, not invented. PASS.
- VII (provenance, licence): no source PDF or copyrighted text copied; the PDF cache stays outside git. PASS.
- Experiment registration (owner 2026-12-07): repath.cpp list read only, 0 registration files in any merge list. PASS.

Post-design re-check: same result; the data model adds no write path to any protected file.

## Project Structure

### Documentation (this feature)

```text
specs/rp-189-docs-lab-inventory-merge/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/inventory-tsv.md     # column contract of the inventory TSV (also read by RP-233)
└── checklists/requirements.md, checklists/inventory-review.md

docs/lab/research-review-audit/rp-189/
├── inventory.tsv                  # one row per in-scope file
├── registration-paths.txt         # repath.cpp rule recomputed on the walk commit
└── merge-map.md                   # counts, folder rules, the 19, parked records, reviews.md 21-22
```

### Source Code (repository root)

None. No source, test, tool, script or CMake file is touched.

**Structure Decision**: outputs live beside the other RP review folders (rp-200..202) as dated records that retire with
`research-review-audit/` after X06 (target T8).

## Complexity Tracking

No constitution violation to justify.
