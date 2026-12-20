# Implementation Plan: Energy section inspection (MG-1438)

**Branch**: `feat/g-brief-critique` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

`analysis::buildEvaluationView` already computes the raw MG-276 energy per bar and divides by the busiest bar; it now
also keeps that denominator (`energyScaleRaw`, `energyScaleBar`). `arrange::buildEnergyCurve` copies it into the curve
and counts each section's bars with material. A new Qt-free `arrange::inspectEnergySection(curve, section)` returns the
section's per-bar rows, target, mean, "n of m bars" and the scale denominator, with a readable `text()`. The studio's
EnergyCurvePanel shows that text for the selected section in a new label (`energySectionInspection`) and refreshes it
on selection and document changes. Existing curve text, descriptions and values are unchanged (no CHART read).

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (panel only) | **Primary Dependencies**: mg_core analysis (evaluation_view),
arrange (energy_curve); mg_gui panel | **Testing**: new `backlog.cap_0125.ac01_inspect_energy_section`
(mg_core_tests program energy_section_inspect_check, planted song); new slot in the existing GUI test of the panel
(test_energy_curve_panel, offscreen); `core.energy_curve` unchanged | **Constraints**: mg_core Qt-free; additive fields
only; no metric value changes

## Constitution Check

- Qt-free core: inspection lives in mg_core arrange. PASS.
- Measurements are descriptors with their caveat; the inspection states the scale, no quality claim. PASS.
- Accessible names for the new label (non-colour, spoken). PASS.
- No CHART value change. PASS.

## Project Structure

```text
include/midigenesis/analysis/evaluation_view.h   # energyScaleRaw, energyScaleBar
src/analysis/evaluation_view.cpp
include/midigenesis/arrange/energy_curve.h       # scale fields, barsWithMaterial, SectionInspection, inspectEnergySection
src/arrange/energy_curve.cpp
src/gui/energy_curve_panel.h/.cpp                # inspection label, inspectionText()
tests/core_standalone/energy_section_inspect_check.cpp, tests/arrangement.cmake
tests/gui/test_energy_curve_panel.cpp            # inspection slot
```

Artifacts: [research.md](research.md), [data-model.md](data-model.md), [contracts/section-inspection.md](contracts/section-inspection.md), [quickstart.md](quickstart.md). Post-design check: PASS.
