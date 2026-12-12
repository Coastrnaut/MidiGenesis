# Implementation Plan: Plan-then-compile versus direct notes and plan format (RP-240)

**Branch**: `research/rp-240` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-240-plan-vs-direct-notes/spec.md`

## Summary

A research-only record. Read all 38 rows of `docs/lab/paper/findings/RP-240.tsv` against the recorded runs and the
paper text, end each row with one outcome, write the matched comparison design (research.md), distil reusable rules,
and summarise. No code, no build, no run, no spend.

## Technical Context

**Language/Version**: none (documents only; TSV and Markdown)
**Primary Dependencies**: read-only sources: the findings table, `git show <blob>` for blob sources, the paper nodes
(`docs/lab/paper/argument-nodes/`), `docs/lab/paper/exp/x8-results.md`, `docs/lab/paper/deviations.md`, the RC1
records under `C:/GIT/MidiGenesis-out/rc1/offline/` (E02-r2, E06-r2, E29-r2, E42-r2, E56/57/58-r2) and
`docs/lab/research-review-audit/rc1-corpus-entries-ruling-draft.md`
**Storage**: files only
**Testing**: structural checks in quickstart.md (row counts, allowed outcomes, size limit); no ctest
**Target Platform**: n/a
**Project Type**: research record
**Performance Goals**: n/a
**Constraints**: holdout paths never touched; steer.md, codex tables, docs/lab/owner and `.specify/feature.json` never
opened; edits only in this folder, `docs/lab/paper/findings/RP-240-outcomes.tsv` and
`docs/lab/paper/rules/RP-240-plan-vs-direct-notes.md`
**Scale/Scope**: 38 rows; 3 proposed asks; 3 owner questions (expected, see research.md)

## Constitution Check

- I (native toolchains): no build. Pass.
- II (offline, deterministic core): no network, no provider call. Pass.
- V (evidence-backed delivery): every outcome cites a file:line or a recorded result. Pass.
- VI (honest, no unsupported claims): not_estimable results are cited as state, never as support; RC1 results keep
  their exploratory label. Pass.
- VII (provenance, privacy): no holdout access; quotes under 15 words. Pass.

Post-design re-check: unchanged, pass.

## Project Structure

```text
specs/rp-240-plan-vs-direct-notes/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, status.md
└── checklists/
docs/lab/paper/findings/RP-240-outcomes.tsv      (stays off main)
docs/lab/paper/rules/RP-240-plan-vs-direct-notes.md  (goes to main)
```

**Structure Decision**: brief v2 paths (owner 2026-12-12). No contracts/ folder: no external interface.

## Phases

- Phase 0: research.md (evidence read, outcome per row, matched design, asks, owner questions). Done in this step.
- Phase 1: data-model.md (outcome line, ask, owner question, rule), quickstart.md (checks). Done in this step.
- Implement: write the outcomes file (two commits: rows 1-25, 26-38), the rules file, status.md.

## Complexity Tracking

None.
