# Implementation Plan: Shadow Spec Kit projection, then workflow pilot

**Branch**: `specs/r8-1171-1182` (spec folder `specs/1179-mg-1179-shadow-spec-kit-projection-then-workflow-pilot`) | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1179-mg-1179-shadow-spec-kit-projection-then-workflow-pilot/spec.md`

**Parked**: the shadow (wave 1) starts only after rc.2 and the owner's unpark; the pilot (wave 5) only after a separate
owner amendment (11.10 Q5). Nothing here is implemented before then.

## Summary

Add three read-only steps to the docs command `manual/_env/docs.py`: `specs-guard` (SHA-256 of every tracked file under
`specs/` before and after the build, plus the `spec-copy` scan), `projection` (one include-only page per spec folder,
written only under `build/docs-inputs/specs-pages/`) and `pilot-check` (refuses the pilot without an owner amendment
file). The docs job (MG-1173) runs `specs-guard --before`, the build, then `specs-guard --after`. The pilot itself is a
later wave run under its amendment.

## Technical Context

**Language/Version**: Python 3.12 standard library inside the locked docs environment (docs exception); MyST include
pages

**Primary Dependencies**: MG-1171 (rule output form), MG-1172 (`docs.py`, `build/` layout), MG-1173 (docs job and input
allowlist `manual/_env/inputs.txt`), MG-1175 (ledger status adapter), MG-1177 (disposition table for pilot links)

**Storage**: `build/docs-inputs/specs-hashes.txt`, `build/docs-inputs/specs-pages/<folder>.md` (never committed);
fixtures `manual/metamodel/fixtures/shadow-*/`

**Testing**: the three planted fixtures through `docs.py --fixtures`; never registered in CTest

**Target Platform**: docs environment and docs CI job only

**Project Type**: documentation build step

**Performance Goals**: projection under 60 s, guard under 30 s for about 1,200 folders

**Constraints**: one home for spec files (MG-1099 amendment 001); `specs/` and `.specify/` unchanged; no committed
output; holdout paths never read; the docs job never builds the product or runs CTest

**Scale/Scope**: about 1,200 spec folders, about 10,000 files

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS (named exception) | docs Python only, inside the locked environment |
| Spec Kit canonical folders | PASS | read in place; pilot needs the owner amendment and a constitution review then |
| VI Honest quality | PASS | byte check before and after, not a claim |

## Project Structure

```text
specs/1179-mg-1179-shadow-spec-kit-projection-then-workflow-pilot/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/shadow-steps.md
└── tasks.md

manual/_env/docs.py                 (steps specs-guard, projection, pilot-check)
manual/metamodel/fixtures/shadow-write/, shadow-copy/, shadow-pilot/
.github/workflows/docs-ci.yml       (guard before and after the build; MG-1173's file)
```

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/shadow-steps.md](contracts/shadow-steps.md),
[quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
