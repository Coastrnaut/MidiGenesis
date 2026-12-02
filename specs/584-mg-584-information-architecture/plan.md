# Implementation Plan: MG-584 Information architecture

**Branch**: `584-mg-584-information-architecture` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/584-mg-584-information-architecture/spec.md`

## Summary

Audit every user-facing surface of both shells (Studio 2.0 default, classic option) and give each a Round 4 home in
the AI-first studio: a Studio tab with four task pages (Create, Edit, Arrange, Review), a Panels tab where every panel
is anchored in a named task group, contextual panels inside pages, Settings sections, the command palette, or retire.
The single source is a hand-edited JSON catalogue (`docs/round4/ux/ia-catalogue.json`); the checker
`scripts/ia_catalogue_check.py` validates it against the inventories and renders `docs/round4/ux/ia-catalogue.md`.
The design document `docs/round4/ux/information-architecture.md` describes the navigation model, conceptual
wireframes, the moves compared with today, rules and open owner questions. Design only: no C++ change.

## Technical Context

**Language/Version**: Python 3 standard library (checker); JSON and Markdown (data and docs)

**Primary Dependencies**: none beyond the repository (reads `docs/round3/ux/inventory.json`, `scripts/ux_gui_inventory.py`, `src/shell/composer_access.cpp`, `src/shell/consolidation.cpp`, `src/gui/compare_dock.cpp`, `src/gui/role_views_host.cpp`, `docs/round4/round4-plan.md`)

**Storage**: files in the repository

**Testing**: CTest `governance.ia_catalogue` (live check) and `governance.ia_catalogue_negative` (self-test on temp copies, `unittest`)

**Target Platform**: Windows host, Python launched by CTest with `-I`

**Project Type**: design artifact plus governance checker

**Performance Goals**: checker under 10 s (reads about 1 MB of text)

**Constraints**: no network, no GUI, no build products needed; no Qt; no new research sources required (S1010..S1019 reserved if needed)

**Scale/Scope**: about 9 menus, 106 actions, 27 docks, 56 dialogs, 40 dock tabs, 5 pages; about 215 catalogue items

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: no build change; CTest registration only |
| II Offline deterministic core | Pass: checker reads files only; core untouched |
| III Safe optional integrations | Pass: design keeps provider setup explicit, consent first, no automatic connection; fallback announced (owner amendment carried by MG-585) |
| V Test-first evidence | Pass: red-phase log of the checker against an empty catalogue before the catalogue is written; negative self-test |
| VI Honest claims | Pass: wireframes labelled conceptual; no usability or performance claim |
| VII Provenance/privacy/license | Pass: no copied material; existing sources cited |
| Studio 2.0 durable composition | Pass: navigation keeps one song workspace, one selection, one transport; no competing score |

Re-check after design: unchanged (pass).

## Project Structure

### Documentation (this feature)

```text
specs/584-mg-584-information-architecture/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/ia-catalogue-format.md
├── checklists/requirements.md, checklists/review.md
└── tasks.md
```

### Source Code (repository root)

```text
docs/round4/ux/ia-catalogue.json          # single source (hand-edited)
docs/round4/ux/ia-catalogue.md            # rendered by the checker (--write-md)
docs/round4/ux/information-architecture.md
scripts/ia_catalogue_check.py
tests/scripts/test_ia_catalogue_check.py
tests/CMakeLists.txt                      # two add_test lines
.autonomy/evidence/MG-584/                # red/green logs
```

**Structure Decision**: Round 4 UX documents live under `docs/round4/ux/` beside the Round 3 ones, which stay unchanged.

## Interfaces

- `python -I scripts/ia_catalogue_check.py [--root DIR] [--write-md]`: exit 0 and last line
  `ia catalogue: N items, M inventory ids covered, 0 orphans, 0 defects`; exit 1 with one `DEFECT <rule> <id>: why`
  or `ORPHAN <inventory id>` line per problem. `--write-md` rewrites the Markdown rendering first.
- Self-test prints `ia catalogue selftest: all N defects detected`.

## Complexity Tracking

None.
