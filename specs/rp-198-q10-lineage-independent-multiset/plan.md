# Implementation Plan: Q10 lineage and the independent note multiset (RP-198)

**Branch**: `research/paper` (worktree) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-198-q10-lineage-independent-multiset/spec.md`

## Summary

Write two research input files in `docs/lab/research-review-audit/agents-1210b/q9-q11/`: `q10-rule.md` (five origins,
`unattributed`, the Q10 rule, the NE5' comparison, the cause classes model-caused / instrument-caused / ambiguous, the
precedence and the pilot no-go) and `q10-cases.md` (b85r6's 13 and R7's 7 planted cases, one row per variant, plus
b108's (a)-(c), the label swap, ambiguous cases and two dry-run pilot reports, each with expected origin or status, Q10
and cause class). Hash both; hand them to MG-1149 (NE5') and MG-1134 (sidecar AC) as input files; quote the design line
that lists the five origins and leave a keep-note for the design writer. Checker report and RT PASS are blocked tasks.

## Technical Context

**Language/Version**: Markdown only; sha256 with `sha256sum`.
**Primary Dependencies**: b98 part 4 §2, b108 §Q10, b85r6 part 5 §5.2, design v6.5 §7 and §12/§18 (read only).
**Storage**: tracked Markdown in the shared q9-q11 folder and in this spec folder.
**Testing**: grep counts (cause-class counts, rows per source, no placeholders), sha256 re-hash, a scripted check that
every row's Q10 is 0 whenever its cause is not "none".
**Target Platform**: Windows 11 research worktree.
**Project Type**: research documentation (rule text and expected values).
**Performance Goals**: none.
**Constraints**: as RP-197 (outcome-blind, holdout pruned, no builds/tokens/ctest/provider calls/spend, no edits to
design or other agents' folders, no commit, LF).
**Scale/Scope**: about 45 rows.

## Constitution Check

- I-IV: no product change. PASS
- V: expected values precede any checker run; receipts close only with committed artifacts and a non-writer PASS. PASS
- VI: classes describe causes without overclaiming; "model-caused" is defined as arm-attributable on raw records. PASS
- VII: no external data. PASS
- Workflow: full Spec Kit flow; engineering work as a handoff note. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

```text
specs/rp-198-q10-lineage-independent-multiset/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/q10-input-files.md
├── checklists/requirements.md, checklists/review.md
├── tasks.md, handoff-engineering.md, status.md

docs/lab/research-review-audit/agents-1210b/q9-q11/
├── q10-rule.md     (hashed)
└── q10-cases.md    (hashed)
```

**Structure Decision**: same shared folder as RP-197 and RP-199.

## Complexity Tracking

None.
