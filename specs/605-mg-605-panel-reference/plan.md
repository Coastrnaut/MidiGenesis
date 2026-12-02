# Implementation Plan: MG-605 Panel reference

**Branch**: `605-mg-605-panel-reference` | **Date**: 2026-12-02 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/605-mg-605-panel-reference/spec.md`

## Summary

Render a reader-facing reference of every page, window area, dock, dock tab, panel and dialog from the MG-584 IA
catalogue into `docs/round4/panel-reference.md` with one script, `scripts/panel_reference.py`, which writes
(`--write`) or checks (default) the committed file. The check reports undocumented, extra, duplicate-anchor, field,
stale and input defects and is registered as CTest `docs.panel_reference`; `tests/scripts/test_panel_reference.py`
seeds every defect class on temporary copies (`docs.panel_reference_negative`). No C++ change.

## Technical Context

**Language/Version**: Python 3 standard library

**Primary Dependencies**: `docs/round4/ux/ia-catalogue.json` (MG-584) only

**Storage**: repository files; the generated Markdown is committed

**Testing**: CTest `docs.panel_reference` (live) and `docs.panel_reference_negative` (`unittest` self-test on temp roots)

**Target Platform**: Windows host; CTest runs Python with `-I`

**Project Type**: generated documentation plus docs checker

**Performance Goals**: under 5 s (one 160 KB JSON file)

**Constraints**: no network, no GUI, no build products; deterministic LF output; research/design-only speed rule (no
native build; one CMake configure registers the tests)

**Scale/Scope**: 142 documented items today (6 pages, 8 areas, 23 docks, 41 tabs, 4 panels, 60 dialogs), 8 Panels
groups, 4 Studio pages

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: CTest registration only |
| II Offline deterministic core | Pass: reads files only, byte-deterministic output; core untouched |
| III Safe optional integrations | Not affected |
| IV MIDI correctness | Not affected |
| V Test-first evidence | Pass: red-phase log (checker run before the reference exists: every item undocumented) and negative self-test |
| VI Honest claims | Pass: renders the catalogue's "today" state; no claim of a built layout beyond the catalogue |
| VII Provenance/privacy/license | Pass: no external material; no new research source needed |
| Studio 2.0 durable composition | Not affected |

Re-check after design: unchanged (pass).

## Project Structure

### Documentation (this feature)

```text
specs/605-mg-605-panel-reference/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/panel-reference-format.md
├── checklists/requirements.md
└── tasks.md
```

### Source Code (repository root)

```text
scripts/panel_reference.py                 # generator + checker
tests/scripts/test_panel_reference.py      # negative self-test
tests/CMakeLists.txt                       # docs.panel_reference, docs.panel_reference_negative
docs/round4/panel-reference.md             # generated, committed
.autonomy/evidence/MG-605/                 # red/green logs
```

**Structure Decision**: one script owns rendering and checking, so the check is "fresh render equals committed bytes"
plus structural rules that name each defect (FR-006).

## Complexity Tracking

None.
