# Implementation Plan: RP-245 memorisation, copy screening and licence analysis (RP-372..RP-375)

**Branch**: `research/rp-245` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

A doc-only analysis. Each of the 16 findings in the four children of RP-245 (RP-372: 5, RP-373: 4, RP-374: 5,
RP-375: 2) gets one outcome with evidence. Inputs are read-only: the paper text, specs and code on main, the recorded
E04 run in `C:/GIT/MidiGenesis-out/rc1/offline/E04-r2`, the Q9 rule files, sources.csv and the corpus licence note.
Outputs are the outcomes file (off main), the rules file (for main) and status.md with a proposed status per child.

## Technical Context

**Language/Version**: none (Markdown and TSV). One short read-only count of a recorded JSON file and of sources.csv
with `python -I` (no product binary, no build).
**Primary Dependencies**: none.
**Storage**: files in this worktree only.
**Testing**: quickstart checks (row count, outcome values, evidence present, rules file size and rule count).
**Target Platform**: Windows worktree, research/rp-245.
**Project Type**: research analysis record.
**Performance Goals**: not applicable.
**Constraints**: no builds, no binaries, no paid calls, no downloads, no ledger edits, holdout never touched, never
open steer.md, codex-wave or codex-exchange files, docs/lab/owner or `.specify/feature.json`.
**Scale/Scope**: 16 findings, 4 children.

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | No build or toolchain use | PASS (not applicable) |
| II Offline, deterministic | No network; read-only counts reproducible from recorded files | PASS |
| III Modular engines | No product change; asks go to engineering as proposals | PASS |
| IV MIDI correctness | No MIDI written | PASS (not applicable) |
| V Evidence-backed | Every outcome cites file:line or a recorded result | PASS |
| VI Honest claims | Contradictions with recorded results are `reopened`, not softened | PASS |
| VII Provenance, licence | No fetch or redistribution; licence questions go to the owner | PASS |

Post-design re-check: unchanged, PASS.

## Project Structure

```text
specs/rp-245-memorisation-copy-licence/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, status.md
├── contracts/outcomes-and-rules.md
├── checklists/
└── analysis-notes-wip.md          # notes from before the pause (kept)
docs/lab/paper/findings/RP-245-outcomes.tsv        # stays off main
docs/lab/paper/rules/RP-245-memorisation-copy-licence.md   # goes to main
```

**Structure Decision**: one spec folder plus the two output files the brief names.

## Phases

- Phase 0 (research.md): decisions on evidence sources, the E04 counting rule and the owner-question boundary.
- Phase 1 (data-model.md, contracts/, quickstart.md): outcome line, child status and rule formats; checks.
- Implement: per child, read sources, write outcome lines (RP-372 first, it holds the recorded-run finding), then the
  rules file and status.md.

## Complexity Tracking

None.
