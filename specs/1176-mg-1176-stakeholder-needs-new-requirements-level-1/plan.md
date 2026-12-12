# Implementation Plan: Stakeholder needs (new requirements, level 1)

**Branch**: `specs/r8-1171-1182` (spec folder `specs/1176-mg-1176-stakeholder-needs-new-requirements-level-1`) | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1176-mg-1176-stakeholder-needs-new-requirements-level-1/spec.md`

**Parked**: starts only after rc.2, the owner's unpark and Wave 0 acceptance (MG-1171..MG-1175). Nothing here is
implemented before then.

## Summary

Write the product's stakeholder needs top-down as `need` records in `manual/requirements/stakeholder-needs.md`, the
intended workflows in `manual/requirements/workflows.tsv` and a recovery inventory of the pilot subsystem (MIDI I/O by
default) in `manual/requirements/recovery-inventory.tsv`. Raise the MG-1171 metamodel to version 2 (optional `need`
field `coverage = "none yet"`, rules `need-uncovered`, `need-coverage-stale`, `need-source`, `workflow-step`,
`inventory-row`) and extend the one rule check with `--workflows` and `--inventory`. Research's RP-230 inputs are cited
as sources, never copied.

## Technical Context

**Language/Version**: authored Markdown (MyST) and plain tab-separated tables; the MG-1171 rule check (Python 3.12
standard library, docs exception)

**Primary Dependencies**: MG-1171 metamodel and rule check; MG-1172 docs command (`rules` step passes the two tables);
MG-1173 docs job; RP-230 research inputs

**Storage**: `manual/requirements/{stakeholder-needs.md, workflows.tsv, recovery-inventory.tsv}`;
`manual/metamodel/metamodel.toml` (version 2); fixtures under `manual/metamodel/fixtures/needs-*/`

**Testing**: the rule check over the five planted fixtures and the real manual; never registered in CTest

**Target Platform**: docs environment and docs CI job only

**Project Type**: documentation content plus a metamodel extension

**Performance Goals**: rule check over the real needs and tables in under 5 s

**Constraints**: FR-002 (sources are goals, never code alone); FR-008 (research originals stay in place); FR-009 (no
`specs/`, ledger, product or test change; no product reader); no regular expressions

**Scale/Scope**: about 20-60 needs (no quota), 6-10 workflows, one pilot subsystem inventory (about 30-80 rows)

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS (named exception) | only the docs exception's checker is extended |
| II Local-first, offline | PASS | needs include the offline-default and consent goals; nothing runs a provider |
| VI Honest quality | PASS | "none yet" keeps gaps visible; no fabricated listening; observed behaviour is not canonised |
| VII Provenance | PASS | every need has a source kind; research originals referenced in place |

## Project Structure

```text
specs/1176-mg-1176-stakeholder-needs-new-requirements-level-1/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/needs-rules.md
└── tasks.md

manual/requirements/stakeholder-needs.md
manual/requirements/workflows.tsv
manual/requirements/recovery-inventory.tsv
manual/metamodel/metamodel.toml                      (version 2)
manual/metamodel/fixtures/needs-no-source/, needs-uncovered/, needs-stale-note/, needs-bad-step/, needs-bad-row/
manual/_env/rules.py                                 (extended: --workflows, --inventory, five rules)
```

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/needs-rules.md](contracts/needs-rules.md),
[quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
