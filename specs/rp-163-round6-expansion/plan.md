# Implementation Plan: RP-163 Round 6 expansion: fully autonomous features, scriptable studio CLI, evidence release

**Branch**: `research/paper` (research ledger feature RP-163) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-163-round6-expansion/spec.md`

## Summary

Integrate the Round 6 expansion blocks (`docs/lab/round6/tools/blocks/a0..a9_*.py`) with the base tables
(`r6_features.py`, `r6_experiments.py`, `r6_themes.py`), render the four artefacts with `build_proposal.py`, prove
the owner's three requirements (more than 60 research-backed features ending in the Round 6 evidence release; full
autonomy; experiments scripted only through the studio CLI R6-061) with `validate_round6.py` plus one-off checks,
spot-check 10 DOIs at Crossref, fix only clear block defects, and record RP-163 in `docs/lab/round6/ledger.json`.

## Technical Context

**Language/Version**: Python 3 run with `python -I` (stdlib only)

**Primary Dependencies**: none beyond the stdlib; Crossref REST works endpoint (`https://api.crossref.org/works/<doi>`)
for the spot-check, read-only, no key

**Storage**: files under `docs/lab/round6/` (tables, rendered artefacts, ledger)

**Testing**: `validate_round6.py` (exit 0, `errors: 0`), one-off counts in the scratch directory, Crossref spot-check

**Target Platform**: Windows 11 developer workstation (research worktree)

**Project Type**: research documentation generator (proposal tables -> rendered Markdown/JSON)

**Performance Goals**: render plus validate in under 30 s; deterministic output (same tables, same bytes)

**Constraints**: research-only (no src/, CMake, tests, MG specs, `.autonomy/`, `docs/lab/paper/`); no git writes; no
edit of the a9 block; no OpenAlex; no attribution lines; banned words absent; `.specify/feature.json` untouched

**Scale/Scope**: about 180-195 features, about 50-55 experiments, up to 30 themes, 10 blocks

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I Native Windows toolchain: no native code touched - pass.
- II Local-first, offline, deterministic core: renderer deterministic; the only network use is a read-only Crossref
  lookup for verification, the mandated source - pass. The proposal itself forces every R6 feature offline.
- III Modular engines and safe optional integrations: proposal keeps paid/live arms as optional extensions only - pass.
- IV Verified MIDI correctness: not affected.
- V Test-first, evidence-backed: the validator is the acceptance test and runs before the ledger entry is written;
  evidence files listed - pass.
- VI Honest, measurable quality: features treat metrics as diagnostics; no listening or participant claims; nulls
  reported - pass.
- VII Provenance, privacy, license: citations verified at Crossref; no copied music; MIT unchanged - pass.
- Studio 2.0 / workflow: research does not implement product changes; Round 6 stays backlog until the owner starts
  it - pass.

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/rp-163-round6-expansion/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, status.md
├── contracts/README.md       # artefact contract (counts, rules, ledger entry)
└── checklists/requirements.md, checklists/research-quality.md
```

### Source (repository root)

```text
docs/lab/round6/
├── tools/r6_features.py, r6_experiments.py, r6_themes.py   # base tables (read)
├── tools/blocks/a0..a9_*.py                                 # expansion blocks (read; clear-defect fixes only; a9 never edited)
├── tools/build_proposal.py, validate_round6.py              # renderer and validator (run)
├── ledger-proposal.json, prompts.md, experiments-r6.md, round6-plan.md   # rendered outputs
└── ledger.json                                              # RP-163 entry added
```

**Structure Decision**: no new tool file; the renderer already loads every block in filename order and the validator
already enforces the autonomy and studio-CLI rules. Qt-free core boundary: not applicable to this feature (no product
code); the proposal's features keep `mg_core` Qt-free by their own plan texts.

## Complexity Tracking

None.
