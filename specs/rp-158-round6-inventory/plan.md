# Implementation Plan: RP-158 Round 6 inventory

**Branch**: `claude/research-round6-plan-582249` | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-158-round6-inventory/spec.md`

## Summary

Produce `docs/lab/round6/inventory.md`, a read-only audit that maps every paper claim and reason (C01..C20, R1..R4) to
what the software actually does, the gap, the measurement or comparison reviewers and red teams said is missing, the gap
type and Round 5 coverage. Gathering is split across six read-only helpers by pillar (P1, P2, P3, P4, P5a C10-C12, P5b
C13/C14/C19) that write drafts to the session scratchpad; the lead assembles, de-duplicates, recounts, spot-checks at
least 20 citations and writes the roll-up. No code, builds, provider calls or product edits.

## Technical Context

**Language/Version**: Markdown document; Python 3.12 run with `-I` only for counting and validation
**Primary Dependencies**: none new; existing `scripts/quality_gate.py`
**Storage**: files in git (`docs/lab/round6/`, `specs/rp-158-round6-inventory/`)
**Testing**: row and column count check, per-pillar recount, citation spot-check (contract in `contracts/`)
**Target Platform**: repository documentation (Windows checkout)
**Project Type**: research document
**Performance Goals**: n/a
**Constraints**: read-only on `src/`, CMake, presets, tests, MG specs, `.autonomy/ledger.json`; no builds; offline; no
listening or participant claims; quality-gate T10 terms never written
**Scale/Scope**: 20 claims, 80 reason rows, 5 pillars, 32 Round 5 features cross-referenced

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native Windows toolchain | Pass | no build change |
| II Local-first, offline, deterministic core | Pass | no network, no provider; core untouched |
| III Modular engines, safe integrations | Pass | n/a (document) |
| IV Verified MIDI correctness | Pass | n/a |
| V Test-first, evidence-backed | Pass | validation contract defined before writing; spot-check evidence recorded in status |
| VI Honest, measurable quality, no unsupported claims | Pass | FR-007: metrics are diagnostics; no listening/participant claims |
| VII Provenance, privacy, license | Pass | citations by path:line at a pinned revision; no copied music |
| Research lead rules (CLAUDE.md) | Pass | research does not implement; proposals stay backlog |

Post-design re-check: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/rp-158-round6-inventory/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/inventory-format.md
├── checklists/
└── tasks.md
```

### Outputs

```text
docs/lab/round6/
├── ledger.json      # RP-158..RP-162 (research ledger, RP schema)
└── inventory.md     # this feature's deliverable
```

**Structure Decision**: single research document plus its research ledger; no source tree.

## Complexity Tracking

No constitution violations.
