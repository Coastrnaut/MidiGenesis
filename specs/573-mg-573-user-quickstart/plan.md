# Implementation Plan: MG-573 User quickstart

**Branch**: `573-mg-573-user-quickstart` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Write `docs/guides/quickstart.md` for the default Studio 2.0 shell in four parts (first song on the Compose page,
editing in the Edit workspace, offline proposals in the composer workbench, guided export), each citing its tests and
showing native captures from the MG-302 batch where they exist. Replace the classic-studio part of
`docs/guides/tutorial.md` with a pointer. Register `docs.round3_guide_mg573` using the MG-572 checker (sections menus
with OBSOLETE class, keys, tests, shots, links) and extend its self-test with OBSOLETE and SHOT mutations.

## Technical Context

**Language/Version**: Markdown; Python 3 standard library (existing checker)
**Primary Dependencies**: docs/round3/ux/keyboard.md, inventory.json; MG-302 native captures
**Storage**: N/A
**Testing**: CTest `docs.round3_guide_mg573`, `docs.round3_guides_negative`, `docs.check` (links)
**Target Platform**: Windows x64
**Project Type**: documentation
**Performance Goals**: N/A
**Constraints**: no fabricated screenshots; offline; no provider topics beyond links
**Scale/Scope**: one guide (~150 lines), tutorial edit, CMake list extended

## Constitution Check

| Principle | Status |
|---|---|
| V Test-first | Pass: red-phase run of the checker before the guide |
| VI Honest claims | Pass: only native captures; missing screens marked pending; no listening claims |
| VII Provenance/privacy | Pass: offline path only |
| Studio 2.0 rules | Pass: describes the single workspace path; no behaviour change |

Post-design re-check: pass.

## Project Structure

```text
docs/guides/quickstart.md             # new
docs/guides/tutorial.md               # Part 2 replaced by a pointer
scripts/round3_guides_check.py        # unchanged sections (MG-573 already defined)
tests/scripts/test_round3_guides_check.py  # OBSOLETE and SHOT mutations already defined
tests/CMakeLists.txt                  # foreach list gains 573
.autonomy/evidence/MG-573/            # red/green logs
```

## Complexity Tracking

None.
