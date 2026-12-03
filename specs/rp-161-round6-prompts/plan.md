# Implementation Plan: RP-161 Round 6 agent prompts

**Branch**: `claude/research-round6-plan-582249` | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Implementation note (2026-12-03)**: the single table is split into `docs/lab/round6/tools/r6_features.py`, `r6_experiments.py` and `r6_themes.py`; `build_proposal.py` renders ledger-proposal.json, experiments-r6.md, prompts.md (one file, owner 2026-12-03) and round6-plan.md from it; `validate_round6.py` checks all four.

## Summary

Deliverable `docs/lab/round6/prompts.md`, one file (owner 2026-12-03: "all the speckit prompts should be in one big file"), one `## R6-NNN` section per feature. Rendered by `docs/lab/round6/tools/build_proposal.py` from the same feature and experiment table as the ledger proposal and preregistration, so the three cannot drift; validated with validate_round6.py (brief headings, eight skill anchors in order, implement prompt presets, no forbidden terms).

## Technical Context

**Language/Version**: Markdown and JSON documents; Python 3.12 with `-I` for generators and validators only
**Primary Dependencies**: existing `scripts/quality_gate.py`; inventory `docs/lab/round6/inventory.md`
**Storage**: files in git under `docs/lab/round6/` and `specs/rp-161-round6-prompts/`
**Testing**: `python -I docs/lab/round6/tools/validate_round6.py` (structure, cross-links, coverage) and the quality-gate scan
**Target Platform**: repository documentation
**Project Type**: research planning document
**Constraints**: research boundary (no product edits, no MG IDs, no engineering ledger edits); no builds, provider calls or downloads
**Scale/Scope**: about 50 proposed features, about 22 experiments, 20 claims

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native Windows toolchain | Pass | planning documents only; proposed features keep MSVC/CMake/Qt 6 |
| II Local-first, offline, deterministic core | Pass | every proposed feature keeps mg_core Qt/network-free; LLM arms are capped, opt-in, mock first |
| III Modular engines, safe integrations | Pass | no new provider paths beyond existing consent/budget pipeline |
| IV Verified MIDI correctness | Pass | export/roundtrip features add checks, never relax them |
| V Test-first, evidence-backed | Pass | each proposed feature names ctest targets and evidence files |
| VI Honest, measurable quality | Pass | no listening or quality claims; metrics are diagnostics; nulls reported |
| VII Provenance, privacy, license | Pass | independent fixtures; no copied music or corpora; downloads need owner approval |
| Research boundary (CLAUDE.md) | Pass | research writes proposals only; no src/, CMake, tests, MG specs or engineering ledger edits |

Post-design re-check: unchanged, all pass.

## Project Structure

```text
docs/lab/round6/
├── round6-plan.md          # RP-159
├── ledger-proposal.json    # RP-160
├── prompts.md              # RP-161 (one file, one section per feature)
├── experiments-r6.md       # RP-162
└── tools/
    ├── build_proposal.py   # feature table -> ledger-proposal.json
    └── validate_round6.py  # validator for all four deliverables
```

**Structure Decision**: one shared feature table drives the proposal; plan, prompts and preregistration cite it by R6 and E IDs.

## Complexity Tracking

No violations.
