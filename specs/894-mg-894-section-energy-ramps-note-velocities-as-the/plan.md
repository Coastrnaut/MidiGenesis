# Implementation Plan: Section ENERGY ramps note velocities as the MGL grammar says

**Branch**: `feat/mg-894-895-energy-composite` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/894-mg-894-section-energy-ramps-note-velocities-as-the/spec.md`

## Summary

A section ENERGY must scale note velocities as docs/mgl/grammar.md says. Today a constant ENERGY reaches only engines with an `energy` parameter (drums: pattern thresholds only) and the MG-637 ramp runs only for `ENERGY a TO b` with a != b, relative to a. The fix adds one Qt-free core function, `applySectionEnergy`, in the MGL directives module: every note of a section cell with a declared ENERGY gets the factor g(e(t)) / g(0.5), g(e) = 0.6 + 0.4 e, e(t) the linear interpolation from a to b by onset. The compiler calls it in place of the ramp-only call (one hunk near the end of the per-cell realisation). Plans without ENERGY, and sections whose ENERGY starts at 0.5, are byte-identical; every other changed committed hash is listed in the hash change table below and in the implementation notes.

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64)
**Primary Dependencies**: mg_core only (src/mgl); no Qt, no network
**Storage**: N/A (compiled compositions; committed fixtures and pins)
**Testing**: CTest; one standalone core check program (mg_core_tests runner) and one CMake-script CLI test over `midigenesis_ws`
**Target Platform**: Windows x64 desktop
**Project Type**: desktop application with a Qt-free core library and CLI hosts
**Performance Goals**: one multiply and round per note; no measurable compile-time change
**Constraints**: mg_core Qt-free; deterministic (no random draws added); only velocities change; no R6-004 songs, E03 output or out/r6-holdout read
**Scale/Scope**: one function (about 15 lines), one compiler call site, grammar and coverage text, two new tests, one updated MG-653 scenario, pin/golden updates as found by the full suite

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status | Note |
|---|---|---|
| I. Native Windows toolchain | Pass | MSVC + CMake presets only |
| II. Local-first, offline, deterministic core | Pass | core change in src/mgl, no Qt, no network, no new random draws |
| III. Modular engines, safe optional integrations | Pass | engines unchanged; drum `energy` / `energy_velocity` keep MG-653 meaning |
| IV. Verified MIDI correctness | Pass | velocities stay 1..127 (clamp); export test reads the written SMF |
| V. Test-first, evidence-backed | Pass | tests written first (red on main for the grid and ramp-start, green after) |
| VI. Honest, measurable quality | Pass | behaviour now matches the grammar text; no quality claim |
| VII. Provenance, privacy, license | Pass | hand-built fixtures written for this feature; no copied music |
| Fixture hashes preserved or versioned | Pass (with table) | neutral plans unchanged (tested); changed hashes listed with the note "MG-894: section ENERGY velocity factor"; determinism pins get new versions |

No violations; Complexity Tracking is empty.

## Design

1. `include/midigenesis/mgl/directives.h` / `src/mgl/directives.cpp`: add
   `void applySectionEnergy(std::vector<Note>& notes, Tick s0, Tick s1, double a, double b);`
   For each note: t = clamp((start - s0) / (s1 - s0), 0, 1) (t = 0 when s1 <= s0), e = clamp(a + (b - a) t, 0, 1),
   v = lround(velocity * (0.6 + 0.4 e) / 0.8), clamped to 1..127. No-op when a == b == 0.5 (factor 1 exactly; keeps
   bytes without relying on floating-point identity). `applyEnergyRamp` stays (its MG-637 unit tests and contract stay).
2. `src/mgl/compiler.cpp` (only the hunk at the MG-637 ramp call, about line 522; lead approval 2026-12-06 with slot-8
   editing another hunk of the same file; no seam or theory checker calls added): replace
   `if (start && end && end != start) applyEnergyRamp(...)` with `if (cell.energyStart) applySectionEnergy(out1.notes, s0, s1, *cell.energyStart, cell.energyEnd.value_or(*cell.energyStart));`.
   The call stays after TENSION dynamics (applyTension at line 443) and after the THEME/PHRASE tiling, so it covers every note of the cell as the ramp did.
3. Byte identity for ramps starting at 0.5: old ramp v * g(e)/g(0.5) equals the new factor exactly (same expression), so `ENERGY 0.5 TO b` keeps its hash.
4. Text: docs/mgl/grammar.md SECTION paragraph states the rule (factor, neutral 0.5, interpolation, order with TENSION, rounding and 1..127); `src/mgl/coverage.cpp` descriptions of `section.energy` and `section.energy_to` follow. If the coverage text is part of a generated doc or golden (MGL coverage page), regenerate it.
5. Tests:
   - `tests/core_standalone/r6_energy_velocity_monotone_check.cpp` → `core.r6_energy_velocity_monotone`: grid 0.0..1.0 on `tests/fixtures/mgl/energy/grid.mgl` (template with ENERGY substituted), section and per-track means strictly increasing, no note at 1 or 127, per-note non-decreasing on pitched tracks, only velocities differ from ENERGY 0.5; ramps up/down on `ramp.mgl` (a PHRASE tiled); ramp start equals constant start; neutral plans (no ENERGY, 0.5, 0.5 TO 0.8) equal pinned composition hashes recorded before the change; factor values 0.75 / 1 / 1.25 at 0 / 0.5 / 1 (the grammar numbers).
   - `tests/cli/r6_energy_velocity_export.cmake` → `cli.r6_energy_velocity_export`: `midigenesis_ws studio export --mgl <plan> --format mid --out DIR --json` for the 11 grid plans; then runs the same check program in its `smf` mode, which reads the exported .mid files with the core MIDI reader (note-on velocities above 0) and checks strictly increasing means and equality with the core-compiled means. Fixture plans are written into the test work folder from the template.
   - `tests/core_standalone/r6_energy_response_check.cpp` (MG-653): the scenario "section ENERGY 0.1 and 0.4 identical without opt-in" becomes "same drum onsets and keys, different velocities" (FR-010), marked MG-894.
6. Hash change table: run the full Release suite; every failing pin/golden caused by velocity changes is updated (determinism pins: new version entries with `cmake -DCLASS=pins -DREASON="MG-894: section ENERGY velocity factor" -P cmake/goldens_update.cmake` or the file's own versioning) and listed in `implementation-notes.md` (file, old, new). A failure in any file whose input is an R6-004 song is updated by value only (no reading, rendering or measuring of the song), listed, and reported to the lead.

## Hash change table

Filled during implementation in `implementation-notes.md` (file, pin or golden, old value, new value, note "MG-894: section ENERGY velocity factor").

## Project Structure

### Documentation (this feature)

```text
specs/894-mg-894-section-energy-ramps-note-velocities-as-the/
├── plan.md              # This file
├── research.md          # Phase 0
├── data-model.md        # Phase 1
├── quickstart.md        # Phase 1
├── contracts/
│   └── section-energy-velocity.md
├── checklists/
└── tasks.md             # /speckit-tasks
```

### Source Code (repository root)

```text
include/midigenesis/mgl/directives.h     # applySectionEnergy declaration
src/mgl/directives.cpp                   # applySectionEnergy
src/mgl/compiler.cpp                     # one call-site hunk (MG-637 ramp call)
src/mgl/coverage.cpp                     # section.energy / energy_to descriptions
docs/mgl/grammar.md                      # SECTION paragraph
tests/fixtures/mgl/energy/               # grid.mgl, ramp.mgl, neutral plans (hand-built)
tests/core_standalone/r6_energy_velocity_monotone_check.cpp
tests/core_standalone/r6_energy_response_check.cpp   # MG-653 scenario update
tests/core/CMakeLists.txt                # core.r6_energy_velocity_monotone
tests/cli/r6_energy_velocity_export.cmake
tests/cli/CMakeLists.txt                 # cli.r6_energy_velocity_export
```

**Structure Decision**: single core library change plus tests in the existing core_standalone and cli test folders.

## Complexity Tracking

None.
