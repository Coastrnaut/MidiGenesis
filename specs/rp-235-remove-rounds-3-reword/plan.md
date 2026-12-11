# Implementation Plan: Remove rounds 3 - reword live text (RP-235)

**Branch**: `research/paper` (worktree, no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

Run the rewording in waves. W1 is RP-195 (done tonight; record `docs/lab/research-review-audit/rp-235/wave-1-record.md`).
W2-W6 are planned below with owner, prerequisite and size; each later wave follows RP-195's rules and writes its own record.

## Technical Context

**Language/Version**: Markdown; later Python waves change comments and strings only.
**Primary Dependencies**: RP-233 inventory and allow-list; RP-189 owner, class and reader columns; RP-195 rules.
**Storage**: `docs/lab/research-review-audit/rp-235/wave-N-record.md`.
**Testing**: per-wave quickstart (RP-195 quickstart steps 1-5); Python waves add fixture byte-identity; B27 at the end.
**Constraints**: as RP-195 (holdout excluded; no builds, binaries, tokens, ctest or provider calls in research waves).
**Scale/Scope**: 17,157 live text rows in 213 files (RP-233, walk commit 23c675bff).

## Wave plan (RP-233 live text rows at 23c675bff, grouped by RP-189 owner, class and readers)

| Wave | Files | Live rows | Owner | Prerequisite | Status |
|---|---:|---:|---|---|---|
| W1 research living, 0 code readers | 41 | 784 | research | none | done (RP-195): 4 files, 7 lines changed; record wave-1 |
| W2 research files read by code (for example paper/manuscript.md, paper/experiments.md, songwriter-guide.md) | 18 | 9,030 | research text, engineering readers | paired engineering change (B27), one gated change; most rows are frozen-study names and ids that stay | planned |
| W3 research data and generated files (JSON, JSONL, CSV, generated md) | 35 | 2,687 | research | RP-234 renames first; generated files change only through their generator | planned |
| W4 research Python (mostly docs/lab/round6/tools/) | 27 | 2,282 | research | B29 and the C++ port; byte-identical outputs or retirement | planned |
| W5 engineering-owned files under docs/lab | 90 | 2,367 | engineering | engineering's own change (B27 scope) | handed over |
| W6 shared docs/lab/README.md and owner notes | 2 | 7 | shared / owner | engineering agreement (README); owner notes never edited by research | planned |
| **Total** | **213** | **17,157** | | | |

The 48 live path rows are RP-234's (renames), not this feature's.

## Constitution Check

- VI (honest): wording only, numbers and claims unchanged. PASS.
- VII (provenance): dates, ids, hashes, paths unchanged. PASS.
- Registration and frozen records: untouched in every wave. PASS.
Post-design: unchanged.

## Project Structure

```text
specs/rp-235-remove-rounds-3-reword/          spec, plan, research, data-model, quickstart, tasks, checklists/, status
docs/lab/research-review-audit/rp-235/        wave-1-record.md (W1), later wave-N-record.md
```

## Complexity Tracking

None.
