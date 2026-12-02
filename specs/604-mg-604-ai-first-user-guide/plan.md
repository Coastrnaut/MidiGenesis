# Implementation Plan: MG-604 AI-first user guide

**Branch**: `604-mg-604-ai-first-user-guide` | **Date**: 2026-12-02 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/604-mg-604-ai-first-user-guide/spec.md`

## Summary

Rewrite `docs/guides/quickstart.md` as the AI-first quickstart: eleven `### Step N:` sections (open, Compose with AI,
accept, connect, brief, plan, generate, approve, edit, review, export) plus an offline section, each naming only
commands from the live keyboard map and citing the tests that exercise the step. Extend `scripts/round3_guides_check.py`
with a `MG-604` entry and two new sections, `flow` (eleven steps in order, keyword per step) and `obsolete` (retired
catalogue menus and a reasoned list of obsolete first-run paths); register `docs.round4_guide_mg604`; extend the
negative self-test. The AI composer guide gets a "Start here" pointer to the quickstart flow. Screenshots: reuse the
three MG-302 native captures that still match (Compose page, Edit page, guided export); everything else pending
(MG-609). Documentation and Python only; no C++ change.

## Technical Context

**Language/Version**: Markdown; Python 3 standard library (checker)

**Primary Dependencies**: docs/round3/ux/keyboard.md (live-checked by `test_keyboard_action_map`), docs/round3/ux/inventory.json, docs/round4/ux/ia-catalogue.json (retired routes), CTest registry (`ctest --show-only=json-v1`)

**Storage**: repository files

**Testing**: `docs.round4_guide_mg604`, `docs.round3_guide_mg573` (same file), `docs.round3_guides_negative` (extended)

**Target Platform**: Windows host

**Project Type**: documentation plus docs checker

**Performance Goals**: none

**Constraints**: research/design-only speed rule (no native build; configure to register the CTest entry); no fabricated screenshots; commands only from the live map

**Scale/Scope**: one guide rewritten (~150 lines), one guide pointer, checker +~60 lines, self-test +~6 cases

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: CTest registration only |
| II Offline deterministic | Pass: checker reads files and the CTest list; no network |
| III Safe integrations | Pass: guide states consent before any connection, billing on the person's key, announced fallback |
| V Test-first | Pass: red-phase run of the extended checker on the old quickstart (flow defects) before the rewrite |
| VI Honest claims | Pass: only real captures; pending markers; no usability claim |
| VII Privacy/provenance | Pass: no key text; no copied material |

Re-check after design: unchanged (pass).

## Project Structure

```text
specs/604-mg-604-ai-first-user-guide/   plan.md research.md data-model.md quickstart.md contracts/guide-check.md checklists/ tasks.md
docs/guides/quickstart.md               rewritten
docs/guides/ai-composer.md              "Start here" pointer
scripts/round3_guides_check.py          MG-604 entry, flow and obsolete sections
tests/scripts/test_round3_guides_check.py  negative cases for flow and obsolete
tests/CMakeLists.txt                    docs.round4_guide_mg604
.autonomy/evidence/MG-604/              red/green logs
```

## Complexity Tracking

None.
