# Implementation Plan: Architecture level (arc42, interfaces)

**Branch**: `specs/r8-1171-1182` (spec folder `specs/1178-mg-1178-architecture-level-arc42-interfaces`) | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1178-mg-1178-architecture-level-arc42-interfaces/spec.md`

**Parked**: starts only after rc.2, the owner's unpark and MG-1177. Wave 1 covers the pilot; Wave 4 repeats per
subsystem. Nothing here is implemented before then.

## Summary

Write one architecture page `manual/architecture/architecture.md` in arc42 section order with component `design`
records (responsibility, code location, interfaces, risk), detailed-design records for high-risk components and
`decision` records in ADR form, plus a hand-refreshed interface table `manual/architecture/interfaces.tsv`. Raise the
metamodel to version 4 and extend the one rule check with `--interfaces` and the rules `req-unmapped`, `gap-stale`,
`interface-unknown`, `risk-design`, `decision-fields` and `arc42-order`.

## Technical Context

**Language/Version**: authored Markdown (MyST) and one tab-separated table; the MG-1171 rule check (Python 3.12
standard library, docs exception)

**Primary Dependencies**: MG-1171 (metamodel, rule check), MG-1172 (docs command), MG-1173 (docs job), MG-1177 (system
requirements of the pilot), MG-1168 (`--list-commands` output used when refreshing the interface table by hand)

**Storage**: `manual/architecture/{architecture.md, interfaces.tsv}`; metamodel version 4; fixtures
`manual/metamodel/fixtures/arch-*/`

**Testing**: the rule check over six planted fixtures and the real pilot; never registered in CTest

**Target Platform**: docs environment and docs CI job only

**Project Type**: documentation content plus metamodel extension

**Performance Goals**: rule check over the architecture page and table under 5 s

**Constraints**: FR-009 (no product, test, build-file, `specs/` or ledger change; no product reader); the docs job never
builds or runs the product; arc42 template text not copied

**Scale/Scope**: pilot about 5-15 components, 20-80 interfaces, a few decisions; Wave 4 grows per subsystem

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS (named exception) | docs exception only; no product tool added |
| III Modular engines | PASS | describes existing component boundaries; Qt-free core boundary recorded as a constraint |
| VI Honest quality | PASS | explicit gaps instead of invented mappings; stale interface table reported |
| VII Licence | PASS | arc42 section names only, no template text |

## Project Structure

```text
specs/1178-mg-1178-architecture-level-arc42-interfaces/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/architecture-rules.md
└── tasks.md

manual/architecture/architecture.md
manual/architecture/interfaces.tsv
manual/metamodel/metamodel.toml                       (version 4)
manual/metamodel/fixtures/arch-unmapped/, arch-stale-gap/, arch-no-interface/, arch-unknown-interface/,
  arch-high-risk/, arch-decision/
manual/_env/rules.py                                  (--interfaces, six rules)
```

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/architecture-rules.md](contracts/architecture-rules.md),
[quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
