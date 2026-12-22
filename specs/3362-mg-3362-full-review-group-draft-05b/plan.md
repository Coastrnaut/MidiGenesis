# Implementation Plan: MG-3362 Control-to-metric sweep with a planted inert control

**Branch**: `feat/spec-ahead-9` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free sweep in the orchestration module makes, for each control in a table, 5 settings x 8 seeds x 3 presets of songs
offline. For each preset-and-seed cell it computes the Spearman rho between the setting and the control's target (mean note
velocity), and compares key, tempo, metre and section count across the settings. A new `studio lab sweep` row prints the
`mg.lab.sweep/1` report. Planted controls (inert, tempo-leaking) and a shuffled-setting scoring mode are reachable from the
check program only.

## Technical Context

**Language/Version**: C++20, MSVC (Windows primary), GCC/Clang (Linux, macOS dev)
**Primary Dependencies**: mg_core only (generators, ai, analysis, orchestration are mg_core modules, src/CMakeLists.txt:12)
**Storage**: none. The report goes to stdout, or to `--out` when given.
**Testing**: CTest. A core_standalone check program plus a CLI cmake script.
**Target Platform**: Windows x64 (runs of record), Linux and macOS (dev)
**Project Type**: library module plus a CLI row
**Performance Goals**: 120 songs per control. The CLI test uses a reduced design (`--seeds 2 --presets 1`) to stay under 60 s.
**Constraints**: offline, no provider, deterministic, Qt-free core, no metric registry rows (decision 325)
**Scale/Scope**: 2 shipped controls, 2 planted controls

## Code read for this plan

- `include/midigenesis/ai/ai.h`:
  - 185-200: ConstraintSet (genre, tempo, key, meter);
  - 269-270: `planFromConstraints(c, seed)` and `requestFromPlan(p, seed)`, both deterministic;
  - 271-274: `applyWizardDials(r, complexity, creativity)`. src/ai/ai.cpp:998-1011 moves each `r.sections[i].energy` by
    (complexity - 0.5) x 0.6, clamped to 0..1. It does nothing when the request has no explicit sections, so the sweep
    builds the request from a plan, which fills `sections`.
- `include/midigenesis/generators/song.h`:
  - 39: `genrePresets()`;
  - 53-63: ComposeRequest (tempo, key, sections);
  - 174: `composeSong(req, report)`;
  - 258-263: the section energy feeds the engines' energy and energy_velocity parameters, and `scaleSectionVelocity`.
- `include/midigenesis/generators/generators.h:210`: FormSection {label, type, bars, energy, tension}.
- `include/midigenesis/core/score.h:122-134`: Composition (timeMap, key, sections). Tempo and metre come from the timeMap.
- `include/midigenesis/analysis/experiment_stats.h:233`: `spearman(x, y)`, NaN when undefined.
- `src/cli/studio/studio_lab.cpp:652-664`: `addRow` and `addLabCommand`, where the new `lab sweep` row is added.
- `tests/cli/CMakeLists.txt:1081-1090`: how `cli.r6_studio_lab_commands` is registered (cmake -P, PASS_REGULAR_EXPRESSION).

## Design

1. `include/midigenesis/orchestration/control_sweep.h` and `src/orchestration/control_sweep.cpp`:
   - `struct ControlEntry { std::string id; std::function<void(gen::ComposeRequest&, double)> apply; std::string target;
     int sign; std::vector<std::string> offTarget; }`;
   - `const std::vector<ControlEntry>& shippedControls()`: `complexity` (applyWizardDials(r, s, 0.5)) and `energy` (every
     section's energy = s);
   - `struct SweepDesign { std::vector<double> settings; std::vector<std::uint64_t> seeds; std::vector<std::string> presets;
     bool shuffle = false; }`, default 5 settings, 8 seeds from 20261203, presets techno, synthwave, jazz;
   - `Result<SweepReport> sweep(const std::vector<ControlEntry>&, const SweepDesign&)`.
2. Per cell (preset, seed) and setting:
   - ConstraintSet{genre = preset}, then planFromConstraints, requestFromPlan, the control's apply, composeSong;
   - target: mean velocity over all notes (and notes per bar, reported only);
   - off-target fields: key (tonic and mode), tick-0 tempo, tick-0 metre, section count.
3. Verdicts, in this order: `off_target` (any off-target field differs within a cell), `inert` (the target is identical at
   every setting in every cell), `undetermined` (fewer than half of the cells have a defined rho), `responsive` (median rho times sign
   >= 0.8), else `weak`. A failed compose marks the cell `unavailable`, and that cell counts as undefined.
4. `shuffle`: the settings are paired with the songs in a fixed derangement (setting i is scored against the song made at
   setting (i + 2) mod 5). It is used by the check program only and is not a CLI flag.
5. `src/cli/studio/studio_lab_sweep.cpp`: the `lab sweep` row with `--control`, `--settings`, `--seeds`, `--presets` and
   `--out`. Exit 0 when every swept control is responsive, 5 otherwise, 2 for a usage error. It is registered in
   `addLabCommand`, and the generated command catalog and interface index are regenerated.

## Constitution Check

- I (platforms): no platform code. PASS.
- Qt-free core: control_sweep lives in orchestration, a mg_core module. PASS.
- Offline default: composeSong only, no provider. PASS.
- Stored projects replay unchanged: the sweep reads no project and changes no generator. PASS.
- No metric registry rows (decision 325): the targets are report fields. PASS.
- No silent fallback: a failed cell is `unavailable` and is counted. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

```text
include/midigenesis/orchestration/control_sweep.h      (new)
src/orchestration/control_sweep.cpp                    (new)
src/cli/studio/studio_lab_sweep.cpp                    (new)
src/cli/studio/studio_lab.cpp                          (one row added)
src/cli/studio/studio_core.h                           (one declaration)
tests/core_standalone/control_sweep_check.cpp          (new)
tests/core/CMakeLists.txt                              (one mg_test_program block)
tests/cli/studio/lab/control_sweep_cli.cmake           (new)
tests/cli/CMakeLists.txt                               (one add_test block)
tests/resources/generated/reference/cli/command-catalog.md, interface-index.json  (regenerated)
```

## Complexity Tracking

No constitution deviation. The estimate is about 3 h, so the split is the GUI tooltip part (MG-3362b).
