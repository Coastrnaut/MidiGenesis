# Implementation Plan: RC1 internal closeout record (RP-192)

**Branch**: `research/paper` (worktree; no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-192-rc1-internal-closeout/spec.md`

## Summary

Build the RC1 internal closeout record outcome-blind now: 66 inventory rows with pre-run facts and "unknown (T6)"
cells, the receipts 1-4, M-28/M-29, placeholder, REV-17 and A-D sections, and a disclosure-presence checklist with 42
REV-11 lines plus the Table 11 items. The fill and the non-writer review wait for T6 and RP-031.

## Technical Context

**Language/Version**: Markdown; read-only `git`, `grep`; a one-off `python -I` extraction of table columns from
`experiments.md` and `rc1-disclosure-register.md` (not committed)
**Primary Dependencies**: `docs/lab/paper/experiments.md` §5.1-5.2, §6.1-6.6; `docs/lab/paper/manuscript.md` Slots
D, G, H, Section 6.4, Table 11, Section 8.3; `A/b102/part-2-coverage-receipts-funds.md` §4; `A/b100-minors-log.md`;
`A/b70/part-2-reuse.md`; `rc1-disclosure-register.md` §2; `x06-research-closeout-checklist.md`; `A/rp188-recheck.md` §C
**Storage**: one Markdown note `A/rp192-rc1-closeout-record.md`
**Testing**: row counts; source cited on every non-unknown cell; `grep -c "\- \[ \]"` = 0 on checklists
**Target Platform**: Windows 11 worktree (Git Bash)
**Project Type**: research documentation record
**Performance Goals**: outcome-blind part done before 23:59 EST 2026-12-10
**Constraints**: outcome-blind; no run outputs, cells file, MidiGenesis-out, rulings file or holdout path; no frozen or
registered file edited (experiments-r6.md, frozen.json, preregistration.json, deviations.md, decision-rules.md); no
builds, tokens or paid calls; no commit; no AI attribution
**Scale/Scope**: 66 inventory rows, 4 receipts, 2 minors, 29 placeholders, 42 + Table 11 disclosure lines

## Constitution Check

- I-IV: not touched (no src/, CMake, tests). PASS
- V (evidence-backed): every value cites a source; fill waits for verified files. PASS
- VI (no unsupported claims): "unknown (T6)" instead of any guessed value. PASS
- VII (provenance, privacy): only paths and hashes, no run content. PASS
- Workflow: eight skills; checklists ticked before implement. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

```text
specs/rp-192-rc1-internal-closeout/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, status.md
└── checklists/ (requirements.md, review.md)
docs/lab/research-review-audit/agents-1210b/rp192-rc1-closeout-record.md   # deliverable
```

**Structure Decision**: one working note in the review folder; it points to existing records instead of copying them.

## Phases

- Phase 0 (research.md): row set, pre-T6 value rule, placeholder count reconciliation.
- Phase 1 (data-model.md, quickstart.md). No contracts: no interface.
- Fill phase (blocked): after T6 and RP-031, fill from verified files and run the non-writer review.

## Complexity Tracking

None.
