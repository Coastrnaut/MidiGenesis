# Implementation Plan: MG-1010 AC06 RC1 cost-baseline receipt, post-X06 (RP-238)

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

Now, outcome blind: one research file, `docs/lab/research-review-audit/after-t6/rp238-rc1-cost-receipt.md`, with the
fixed part (definitions, sources and their order of trust, exclusion rules, figure rules, review rule) and an empty
per-entry table and review section. After X06 and RP-192's closeout record, the research lead fills one row per RC1
entry from released files, each figure with file path and sha256, and a non-writer reviewer records PASS.

## Technical Context

**Language/Version**: none (Markdown); checks by `sha256sum` and reading released files after X06
**Primary Dependencies**: RP-192 closeout record (rows and build ids; `specs/rp-192-rc1-internal-closeout/`);
R8F06-AC06 text (`round8/integ:docs/lab/engineering/rounds/round8/round8-master-plan.md` l.697); steer 844e3741f §5
item 6; CLAUDE.md key and refusal rules (attempt 2 on a later key; zero-token refusals)
**Storage**: one research file under `docs/lab/research-review-audit/after-t6/`
**Testing**: quickstart checks (no figure now; after the fill, each figure re-read from its file)
**Target Platform**: repository documents only
**Project Type**: research receipt shell (doc-only)
**Performance Goals**: none
**Constraints**: outcome blind until X06 (no spend ledger, cells file, lane-log result field, MidiGenesis-out content,
rulings-2026-12-10.md, run output or holdout path read); no money, provider call, key, build or binary; no commit (the
research lead commits); no edit to frozen, registered or lead-owned files
**Scale/Scope**: one row per RC1 entry of RP-192 (registered entries, RC1 supplement blocks and paid lines)

## Constitution Check

| Principle | Check |
|---|---|
| III | No provider call or key use; 0 USD. Pass |
| V | Rules fixed before any figure is read; every figure traceable to a file hash. Pass |
| VI | No pooling; uncertain figures stated as uncertain. Pass |
| VII | Holdout never opened; E43/E63 rows "not run, no spend". Pass |
| Workflow | Research changes no product code. Pass |

Re-check after design: pass.

## Project Structure

```text
specs/rp-238-mg-1010-ac06-rc1/                              spec, plan, research, data-model, quickstart, tasks, status, checklists/
docs/lab/research-review-audit/after-t6/rp238-rc1-cost-receipt.md   fixed part now; table and review after X06
```

**Structure Decision**: one file beside the other post-T6 research protocols (X06 follows T6).

## Complexity Tracking

None.
