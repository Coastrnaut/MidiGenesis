# Implementation Plan: Reproduction tracks (RP-222, R19-11)

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

One research file now, outcome blind: `docs/lab/research-review-audit/after-t6/rp-222-reproduction-tracks.md`, holding
the 7 REV-13 legs, the MG-1162 origin and outcome labels, the consistency rule against the reproduction-rules §4
verdicts, and one empty receipt per leg. Receipts are filled after X06 once MG-1162 ships.

## Technical Context

**Language/Version**: none (Markdown)
**Primary Dependencies**: REV-13 plan (rev13-reproduction-plan.md, order 2026-12-09); reproduction-rules.md (§1-§4,
record pins); MG-1162 row (alloc-eng.md B10); RP-033 (done)
**Storage**: Markdown; logs and outputs outside the repository (paths and sha256 only)
**Testing**: quickstart greps
**Constraints**: outcome blind; holdout pruned; 0 USD; no build, binary run, token or commit; REV-13 and
reproduction-rules.md not edited
**Scale/Scope**: 7 legs

## Constitution Check

| Principle | Check |
|---|---|
| I | Windows stays the platform of record; Linux and macOS legs are reproductions only. Pass |
| V | Labels and rules fixed before any output; record read-only. Pass |
| VI | Same-host and same-team limits stated in labels. Pass |
| Scope | Research writes no product code; labels come from MG-1162. Pass |

Re-check after design: pass.

## Project Structure

```text
specs/rp-222-reproduction-tracks/   spec, plan, research, data-model, quickstart, tasks, handoff, status, checklists/
docs/lab/research-review-audit/after-t6/rp-222-reproduction-tracks.md   # protocol now; receipts at run
```

**Structure Decision**: beside the other after-T6 protocols; REV-13 stays the rule source.

## Complexity Tracking

None.
