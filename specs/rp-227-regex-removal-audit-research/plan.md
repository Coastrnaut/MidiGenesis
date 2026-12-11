# Implementation Plan: Regex removal audit: research checkers and docs (RP-227)

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

Now (new files only, under `docs/lab/research-review-audit/rp-227/`): two inventories (regex sites in Python, typed
patterns in docs) with dispositions and routes, a replacement plan for the research-owned rows with planted inputs in
words, and an engineering hand-off by route. Later (blocked): the replacements in research-owned scripts and docs.

## Technical Context

**Language/Version**: none committed (Markdown and two tab-separated tables). Scans are throwaway read-only scripts
in the session scratch folder, run with `python -I`; the method is in the README in words.
**Primary Dependencies**: `git ls-files`; RP-225 `census.tsv` (eligibility of docs/lab scripts); RP-189
`inventory.tsv` (doc owner and class); RP-226 findings for `scripts/experiments`
**Storage**: `docs/lab/research-review-audit/rp-227/`
**Testing**: quickstart.md (recounts match row counts; one disposition per row; no pattern text written)
**Project Type**: research audit (doc-only)
**Constraints**: no edit to existing files; no build, binary, token, ctest or money; no commit; no pattern text
**Scale/Scope**: 163 tracked Python files in the two folders; tracked docs/lab `.md` outside engineering

## Constitution Check

| Principle | Check |
|---|---|
| I, II | No build or binary. Pass |
| III | No provider call; 0 USD. Pass |
| Python rule | No Python added. Pass |
| Workflow | Engineering-owned rows routed, not edited. Pass |

Re-check after design: pass.

## Project Structure

```text
specs/rp-227-regex-removal-audit-research/   spec, plan, research, data-model, quickstart, tasks, status, checklists/
docs/lab/research-review-audit/rp-227/
  README.md         purpose, method, counts, replacement plan, hand-off by route, blockers
  python-sites.tsv  one row per regex site (and one per import-only file)
  doc-patterns.tsv  one row per typed pattern
```

## Complexity Tracking

None.
