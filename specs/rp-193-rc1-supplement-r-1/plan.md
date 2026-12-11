# Implementation Plan: RC1 supplement R-1..R-6 descriptive report (RP-193)

**Branch**: `research/paper` (worktree; no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-193-rc1-supplement-r-1/spec.md`

## Summary

Build the supplement report outcome-blind now: protocol identity and sha256 proof, a block table from the protocol, 105
check rows with definition and evidence sources and "[T6]" verdicts, a fit-log table, a billed/booked spend table and
the descriptive-only wording rules; screen the report for pooled or inferential statements. Fill after T6 and RP-031.

## Technical Context

**Language/Version**: Markdown; read-only `git`, `sha256sum`; a one-off `python -I` row generator (not committed)
**Primary Dependencies**: `docs/lab/research-review-audit/rc1-supplement-spend-plan.md` (943095e2f) §3-§4;
`rc1-supplement-block-checks.md` lines 1-146 only (§0-§4; the Record section from line 434 is not read before T6);
`docs/lab/paper/v2/rp031-stage1-commands.md` (fe52db931, line 265); `docs/lab/paper/experiments.md` §6.1, §6.5;
`docs/lab/paper/v2/paid-supplement-draft.md` (registered sha256 at EXP 684)
**Storage**: one Markdown note `A/rp193-supplement-report.md`
**Testing**: row counts; sha256 recomputation; wording screen; `grep -c "\- \[ \]"` = 0 on checklists
**Target Platform**: Windows 11 worktree (Git Bash)
**Project Type**: research documentation report
**Performance Goals**: outcome-blind part before 23:59 EST 2026-12-10
**Constraints**: outcome-blind; no run outputs, MidiGenesis-out, rulings file, holdout path, block-checks Record
section; no frozen or registered file edited; no builds, tokens, paid calls or commits; no AI attribution
**Scale/Scope**: 6 blocks, 105 checks, 6 fit-log rows, 6 spend rows

## Constitution Check

- I-IV: not touched. PASS
- V: verdicts wait for evidence; sources cited. PASS
- VI: descriptive only, screened to 0 pooled or inferential statements. PASS
- VII: paths and hashes only. PASS
- Workflow: eight skills; checklists ticked before implement. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

```text
specs/rp-193-rc1-supplement-r-1/ (spec, plan, research, data-model, quickstart, tasks, status, checklists/)
docs/lab/research-review-audit/agents-1210b/rp193-supplement-report.md   # deliverable
```

## Phases

- Phase 0 (research.md): sources, Record-section boundary, sha256 method.
- Phase 1 (data-model.md, quickstart.md). No contracts.
- Fill (blocked): verdicts, fit log, spend, block status after T6 and RP-031.

## Complexity Tracking

None.
