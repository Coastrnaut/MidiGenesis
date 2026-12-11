# Implementation Plan: Method 10 independent check against Newcombe Table III (RP-208)

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

One research record, `docs/lab/research-review-audit/rp208-method10-table3-check.md`: (1) sources and limits (PDF not
cached; b11 transcription with pages); (2) the p. 2639 definitions; (3) the reference table: 18 Table III rows with
printed limits and two research implementations' limits and phi to six decimals (b98 `newcombe()` and a short function
written out in the record, with its sha256); (4) tolerance and slip-row rules, fixed now; (5) an empty comparison table
for MG-1129, filled after MG-1129 is recorded pass after T6; (6) the RC1 "method 8" text receipt (taken now, retaken at
comparison time); (7) verdict slots. Differences go to `handoff.md`.

## Technical Context

**Language/Version**: Markdown; arithmetic with `python -I` on a scratch copy of the function written out in the record
(standard library only, no repository import)
**Primary Dependencies**: b11 (Table III transcription, pp. 2641-2642), b98/stats_r8.py (748f80a4b), b18, b26;
manuscript.md and technical-report.md (text receipt); MG-1129 committed goldens and CTest log (later)
**Storage**: Markdown in the repository
**Testing**: quickstart re-runs the function and greps the receipt
**Constraints**: outcome-blind; holdout pruned; no build, binary, token, ctest, provider call or download; no edit to
product, test, frozen or RC1 text files; no commit
**Scale/Scope**: 18 rows x 2 methods; one record, one handoff

## Constitution Check

| Principle | Check |
|---|---|
| I, II | No build, binary or provider call; arithmetic only. Pass |
| V | Reference values fixed and hashed before MG-1129 is read; every row re-computable. Pass |
| VI | Print slip and the uncached-PDF limit stated, not hidden; method 8 stays the RC1 label. Pass |
| VII | Source cited with doi and pages; short quotes only. Pass |
| Workflow | Research changes no product code; findings to engineering by handoff. Pass |

Re-check after design: pass.

## Project Structure

```text
specs/rp-208-method-10-independent-check/   spec, plan, research, data-model, quickstart, tasks, handoff, status, checklists/
docs/lab/research-review-audit/rp208-method10-table3-check.md   # deliverable
```

**Structure Decision**: beside the b11/b18/b26 notes it builds on; the function lives inside the record (no new Python
file, owner 2026-12-05 "few files").

## Complexity Tracking

None.
