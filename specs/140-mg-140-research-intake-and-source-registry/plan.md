# Implementation Plan: MG-140 Research intake and source registry

**Branch**: worktree branch | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/140-mg-140-research-intake-and-source-registry/spec.md`

## Summary

Record a verified, feature-mapped research register for round 2: `docs/research/sources.json`
(machine-readable, authoritative), `docs/research/source-register.md` (human-readable, grouped by
category, feature map, exclusions, license notes) and a pointer section in the existing
`docs/research/round2-musical-intelligence.md`. A stdlib-only offline checker
`scripts/research_check.py` validates the JSON; its unittest `tests/scripts/test_research_check.py`
is written first (red log saved) and registered as CTest `governance.research_register`. Research
verification was performed by live web retrieval on 2026-11-30 (four parallel verification passes
by category, then consolidation); unverifiable candidates are excluded and listed.

## Technical Context

**Language/Version**: Python 3 stdlib (development oracle only, run with `python -I`), Markdown, JSON
**Primary Dependencies**: none (json, re, sys, argparse, pathlib, unittest, subprocess, tempfile)
**Storage**: committed files under `docs/research/`
**Testing**: unittest via CTest (`governance.*` group, `tests/CMakeLists.txt`)
**Target Platform**: native Windows x64 developer/CI host (existing CMake presets)
**Project Type**: governance/documentation tooling inside the existing C++ repo
**Performance Goals**: checker completes in under 2 s on the committed register
**Constraints**: offline (no network in checker/tests); no PDFs or copyrighted text; no C++ changes; do not edit ledger, README, run-gates.ps1, ledger.py
**Scale/Scope**: ≥40 sources (expected ~85), 165 feature IDs

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass — no build change beyond one CTest registration; Python is a dev oracle as for other governance tests. |
| II Offline deterministic core | Pass — no core change; checker offline; deterministic output. |
| III Optional integrations | Pass — no downloads, no network from product; official API docs only recorded. |
| IV MIDI correctness | N/A — no MIDI code touched; SMF spec recorded for later features. |
| V Test-first evidence | Pass — test written first, red run logged at `.autonomy/evidence/MG-140/red-phase-test.log`, then green native CTest log. |
| VI Honest claims | Pass — verification level per source; exclusions listed; checker rejects clearance phrases. |
| VII Provenance/license | Pass — license notes per source (GPL/NC software flagged non-reusable); paraphrase only. |

Post-design re-check: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/140-mg-140-research-intake-and-source-registry/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/research-check-cli.md
├── checklists/requirements.md, checklists/register.md
└── tasks.md
```

### Source Code (repository root)

```text
docs/research/sources.json              # new, authoritative register
docs/research/source-register.md        # new, human-readable register
docs/research/round2-musical-intelligence.md  # preserved; add pointer/status section
scripts/research_check.py               # new, stdlib checker
tests/scripts/test_research_check.py    # new, unittest (written first)
tests/CMakeLists.txt                    # add governance.research_register
.autonomy/evidence/MG-140/              # red/green logs
```

**Structure Decision**: follow the existing governance pattern (`scripts/baseline_check.py` +
`tests/scripts/test_baseline_check.py` + `governance.*` CTest entries).

## Complexity Tracking

No violations.
