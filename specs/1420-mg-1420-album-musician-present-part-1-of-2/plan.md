# Implementation Plan: Boundary cadence labels and the punch join view

**Branch**: `feat/w1-g027-album` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

Core (Qt-free, src/analysis): `boundaryCadenceLabels(const Composition&)` labels every section end from MG-1985's
`sectionCadences` (closing PAC/IAC/HC, open DC/PC/none, unknown) and counts, over the boundaries both readings share,
today's unknowns (MG-756 `seamReport` boundary `cadenceSubtype` empty) against the new ones. `punchJoins(track, begin,
end)` reads the two joins of a scope. Studio (src/gui): `BoundaryCadencePanel` (list + detail; selection emits
`barRequested(int)`) and `PunchJoinPanel` (text view over a track id and scope, re-read on `StudioDocument::changed`).
Neither is docked in this feature (clarification 5). Tests: `core.analysis.boundary_cadence_labels` (mg_core_tests),
`gui.punch_join.boundary_leap` and `gui.boundary_cadence.select_jumps` (mg_studio_tests, offscreen).

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets for the two panels only
**Primary Dependencies**: mg_core (MG-1985 reading, MG-756 seam report); mg_gui for the panels
**Testing**: CTest (mg_core_tests, mg_studio_tests with QT_QPA_PLATFORM=offscreen and a timeout)
**Constraints**: mg_core never links Qt; readings deterministic and offline; panels never edit the song
**Scale/Scope**: two core headers/sources, two panels, two test files

## Constitution Check

| Principle | Status |
|---|---|
| I. Native toolchains | Pass |
| II. Local-first, deterministic core | Pass: readings in mg_core, no Qt, no network |
| III. Modular engines | Pass: new readings and views, nothing existing changed |
| IV. MIDI correctness | Pass: read only |
| V. Proportionate verification | Pass: constructed fixture set with a planted all-unknown reading; offscreen panel tests |
| VI. Honest quality claims | Pass: closing/open describe the harmony, no quality claim |
| VII. Provenance and license | Pass |

Studio 2.0 rules: the views read the document and never commit; no competing mutable score. Post-design re-check:
unchanged.

## Project Structure

```text
include/midigenesis/analysis/boundary_cadence.h, src/analysis/boundary_cadence.cpp     (labels + punch joins)
src/gui/boundary_cadence_panel.{h,cpp}, src/gui/punch_join_panel.{h,cpp}
tests/analysis/boundary_cadence_check.cpp (tests/analysis/CMakeLists.txt)
tests/gui/test_boundary_cadence_panels.cpp (globbed; ctest names added in tests/qt/CMakeLists.txt)
```
