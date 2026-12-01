# Implementation Plan: MG-441 Energy curve

**Branch**: worktree branch (spec dir `441-mg-441-energy-curve`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

The energy curve is a read model in the Qt-free `arrange` module. It combines two sources:

- **Intended energy**: `Composition::sections[i].energy`. For each bar, the target comes from the first section in song order that covers that bar.
- **Measured energy**: the existing MG-276 per-bar measurement, `analysis::buildEvaluationView(song).energy`. It is relative to the busiest bar, and `nullopt` means the bar has no material.

The only mutation is `setEnergyTarget`. It changes a single section's `energy`, rounded to two decimals, and refuses locked sections, values outside 0..1 and unchanged values. The studio applies it through `StudioDocument::apply` as one undo step, which is the MG-327 seam.

Generation is never triggered by a target edit. `requestEnergyGeneration` builds a request value (section, bar range, target) without changing the song. The panel emits that request only from its explicit "Request generation" action, and the composer or regeneration features (MG-113 / MG-245) fulfil it.

- **Core**: `include/midigenesis/arrange/energy_curve.h`, `src/arrange/energy_curve.cpp`
  - `struct EnergyPoint { int bar; std::optional<double> target; std::optional<double> measured; int section; bool overlap; }`
  - `struct SectionEnergy { std::size_t index; std::string label; int startBar, bars; double target; std::optional<double> measuredMean; std::optional<double> difference; bool locked; std::string description; }`
  - `struct EnergyCurve { std::string fingerprint; std::vector<EnergyPoint> points; std::vector<SectionEnergy> sections; std::string note; std::string text() const; }`
  - `Result<EnergyCurve> buildEnergyCurve(const Composition&)` passes MG-276 errors through.
  - `Status setEnergyTarget(Composition&, std::size_t section, double value)` reports `energy.bad_section`, `energy.locked`, `energy.bad_value` or `energy.no_change`.
  - `struct EnergyGenerationRequest { std::size_t section; std::string label; int startBar, endBar; double target; std::string fingerprint; }`
  - `Result<EnergyGenerationRequest> requestEnergyGeneration(const Composition&, std::size_t section)` reports `energy.bad_section` or `energy.locked`.
- **GUI**: `src/gui/energy_curve_panel.{h,cpp}` provides `EnergyCurvePanel(StudioDocument*)`. It is not docked. Controls:
  - `energyCurveChart`: a painted widget with an intended step line and a measured polyline, plus a non-colour cue (a dashed line for intended). Its accessible description is the curve text.
  - `energyCurveList`: one row per section.
  - `energyTargetSection`, `energyTargetValue`, `energySetTarget`, `energyRequestGeneration` and `energyCurveStatus`.
  - The signal `generationRequested(EnergyGenerationRequest)` is emitted only by the request button.

## Technical Context

**Language/Version**: C++20 /W4 /WX; Qt 6 Widgets for the panel only.
**Testing**:
- `tests/core_standalone/energy_curve_check.cpp` (`core.energy_curve`) checks:
  - per-bar measured values equal `buildEvaluationView` and targets equal the covering section's target
  - section means and differences, overlap handling, and the cases with no sections and no notes
  - a target edit changes only that value: the JSON is identical after restoring that one field, and undo is exact
  - refusals for locked sections, out-of-range values and unchanged values
  - requests have correct bars and target, leave the song unchanged, and are refused for locked sections
- `tests/gui/test_energy_curve_panel.cpp` checks:
  - accessible names
  - a keyboard target edit is one undo step, with notes identical and no request emitted
  - the explicit request emits exactly one request and leaves the song unchanged
  - a locked section is refused
**Constraints**: no schema change; the measurement is reused, not reimplemented.

## Constitution Check

- II: Qt-free and deterministic. Pass.
- VI: the measurement is labelled relative and an estimate, with no quality claim. Pass.
- Studio 2.0 human control: generation happens only on an explicit request. Pass.

## Project Structure

```text
include/midigenesis/arrange/energy_curve.h, src/arrange/energy_curve.cpp (new)
src/gui/energy_curve_panel.{h,cpp} (new, not docked)
tests/core_standalone/energy_curve_check.cpp, tests/gui/test_energy_curve_panel.cpp, tests/arrangement.cmake
docs/round3/research/mg-441-energy-curve.md; S310 and S062 also inform MG-441 (no new ID needed)
docs/round3/ux/capability-map.md
```
