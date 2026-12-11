# Implementation Plan: Research Python readability (docs/lab tools) (RP-225)

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

Now (new files only, under `docs/lab/research-review-audit/rp-225/`): a census of every tracked `.py` file under
`docs/lab` with its eligibility for edits, the readability checklist, findings and a planned change for each eligible
script, and an equivalence check per planned edit. Later (blocked): the edits themselves, one script per change, each
with a byte-identical before/after run and a checklist pass.

## Technical Context

**Language/Version**: none committed (Markdown and one tab-separated census). The census comes from a throwaway
read-only script in the session scratch folder, run with `python -I` (syntax-tree scan, sha256, fixed-string
`git grep`); its method is written in words in the README.
**Primary Dependencies**: `git ls-files docs/lab` (holdout excluded); RP-189 `inventory.tsv` (class and action) and
`registration-paths.txt`; Round 8 plan text on `round8/refactor` (R8F33..R8F36) for the port list
**Storage**: `docs/lab/research-review-audit/rp-225/`
**Testing**: quickstart.md (row count, line total, every row has an eligibility value)
**Target Platform**: repository documents only
**Project Type**: research audit and plan (doc-only)
**Constraints**: no edit to any existing file; no build, binary, token, ctest or money; no commit; plain English
**Scale/Scope**: 110 tracked `.py` files, 31,345 lines at b5f1fae94 (the allocation's 108 / 30.9k was an earlier count)

## Constitution Check

| Principle | Check |
|---|---|
| I, II | No build or binary. Pass |
| III | No provider call; 0 USD. Pass |
| Python rule (CLAUDE.md) | No Python added; planned edits keep standard library and `python -I`. Pass |
| Round 8 all-C++ (owner 12-07) | Port-list files are never edited. Pass |
| Workflow | Research edits only research files, after blockers. Pass |

Re-check after design: pass.

## Project Structure

```text
specs/rp-225-research-python-readability/   spec, plan, research, data-model, quickstart, tasks, status, checklists/
docs/lab/research-review-audit/rp-225/
  README.md        purpose, method in words, counts by eligibility, findings and planned edits, blockers
  census.tsv       one row per tracked .py file under docs/lab
  checklist.md     the per-file readability checklist
```

**Structure Decision**: findings and planned edits live in the README next to the census so one link serves the
writer who later makes the edits.

## Complexity Tracking

None.
