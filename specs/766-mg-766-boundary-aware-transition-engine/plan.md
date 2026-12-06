# Implementation Plan: Boundary-aware transition engine

**Branch**: `spec/mg-766-boundary-engine` (Spec Kit up to analyze; a build slot implements on its own group branch) | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/766-mg-766-boundary-aware-transition-engine/spec.md`

## Summary

In MG-760's boundary-aware engine mode, the MGL compiler runs a new deterministic generator step on every ENGINE cell
whose engine (the one that actually ran) is in the registry's `transition` category and whose section is followed by
another section. The step shapes only the last bar before the boundary: pitched roles get a pickup (the last note moves
to the nearest approach tone of the arrival root and is held to the boundary), drum and percussion roles get a fill
ramp (velocities non-decreasing in onset order). It reads only the MG-673 position-in-form cue (`gen::FormCue`), the
cell span, the declared chord at the boundary and the plan's key, draws no random numbers and adds or removes no note.
The MG-760 melody close is skipped for transition cells. No new flag value: `--engine-mode boundary-aware` on
`midigenesis mgl compile` and `midigenesis_ws studio reproduce` (MG-760) selects both families. A CMake governance
check proves that neither the step nor the engine path names a held-out measure; the core test proves the step's rule
set is disjoint from the E29 guard set.

## Technical Context

**Language/Version**: C++20 (MSVC), CMake

**Primary Dependencies**: mg_core generators (`src/generators/transition_generation.cpp`,
`include/midigenesis/generators/transition_generation.h`, MG-760's `EngineMode` in
`include/midigenesis/generators/math.h`), MGL compiler (`src/mgl/compiler.cpp`); orchestration's
`e29HeldOutGuardIds`/`objectiveGuardOverlap` (MG-758, `include/midigenesis/orchestration/autonomy_loop.h`) in the
core test only

**Storage**: N/A

**Testing**: `core.r6_boundary_transitions` (mg_core_tests program), `cli.r6_engine_mode_transition` (cmake -P script
driving `midigenesis` and `midigenesis_studio_core`), `governance.r6_boundary_transition_heldout` (cmake -P script)

**Target Platform**: Windows x64

**Project Type**: desktop app with Qt-free core and CLI

**Performance Goals**: the step is O(notes in the cell) per cell; no measurable compile-time change

**Constraints**: Qt-free core; default mode byte-identical; no RNG draws; no note added or removed; no new diagnostic,
error or exit code; no new flag value; no change to the frozen seam files (FR-012)

**Scale/Scope**: one generator function plus one rule-set function, a two-line compiler hook, three tests, five planted
songs

## Constitution Check

- I toolchain: C++/CMake only; the governance check is a CMake script. PASS
- II offline deterministic core: pure function, no I/O, no RNG, no network, 0 USD. PASS
- III modular engines: opt-in mode, default untouched, engine registry and catalog unchanged (no new engine id, no
  new parameter). PASS
- IV MIDI correctness: notes stay inside the cell and the register; no duplicate (same start and pitch) is created;
  velocities stay in 1..127. PASS
- V test-first: the three tests are written and fail before the step and the hook. PASS
- VI honest claims: no quality claim; the by_construction seam labels are published (FR-011); E17 measures the mode.
  PASS
- VII provenance/MIT: general transition devices (approach tone, crescendo fill), no copied music. PASS
- Qt-free core boundary: generators and mgl are mg_core; cli links mg_core only; the core test links mg_core only.
  Post-design: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/766-mg-766-boundary-aware-transition-engine/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, started.json
├── contracts/boundary-transition.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/generators/transition_generation.h  # applyBoundaryTransition, boundaryTransitionRules
src/generators/transition_generation.cpp                 # the boundary step (no new include)
src/mgl/compiler.cpp                                     # hook after the cadence loop; skip the MG-760 close for transition cells
tests/r6/boundary_transitions/boundary_transitions_check.cpp   # core.r6_boundary_transitions
tests/r6/boundary_transitions/engine_mode_transition.cmake     # cli.r6_engine_mode_transition
tests/r6/boundary_transitions/heldout_check.cmake              # governance.r6_boundary_transition_heldout
tests/r6/boundary_transitions/songs/*.mgl                      # planted songs
tests/core/CMakeLists.txt, tests/cli/CMakeLists.txt, tests/governance/CMakeLists.txt   # registrations
```

No CLI source changes: the flag, its usage text, the reproduce `engine_mode` field and the command catalog are MG-760's.

**Structure Decision**: the step lives with the transition family in src/generators (Qt-free core, the ledger's file)
and is invoked by the compiler, which owns the cue and the cell span (same pattern as MG-760, research R1).

## Design

1. Declarations in `transition_generation.h` (namespace `mg::gen::tr`):
   - `void applyBoundaryTransition(std::vector<Note>& notes, const FormCue& form, const Context& ctx, Tick cellStart, Tick cellEnd, TrackRole role, int low, int high);`
   - `std::vector<std::string> boundaryTransitionRules();` returns `transition.pickup_approach`,
     `transition.pickup_end`, `transition.fill_ramp` (FR-010).
2. `applyBoundaryTransition`:
   - Boundary test: return unchanged unless `form.sectionIndex >= 0 && form.sectionIndex + 1 < form.sectionCount`
     (the end of the last section is the song end, not a boundary; seam contract "Boundaries") and `cellStart < cellEnd`.
   - Window: `w = ctx.barTick(ctx.timeMap.tickToBar(cellEnd - 1).bar)` (the bar holding `cellEnd - 1`), clamped to
     `>= cellStart`. Window notes: `start` in `[w, cellEnd)`. None: unchanged.
   - Drums or Percussion role (fill, `transition.fill_ramp`): window notes in (start, pitch) order; running
     `v = max(v_i, v_prev)`; only velocities change.
   - Other roles (pickup): skip when any `form.cadences` entry has `end == cellEnd` (a declared cadence span ends at the
     boundary; MG-673 shaping kept). Last note = window note with the greatest start, ties highest pitch. Arrival root
     `r` = root pitch class of `ctx.chordAt(cellEnd)` when it is non-null and has a root, else `ctx.key.tonic mod 12`.
     Approach pitch classes = the nearest pitch class of `ctx.scale()` strictly above `r` (mod 12) and the nearest
     strictly below `r`; `r` itself is excluded. Candidates: pitches in `[max(0,low), min(127,high)]` with an approach
     pitch class, not already sounding as another note with the same start, ordered by `|p - last.pitch|`, then lower
     pitch. None: unchanged. Otherwise set the pitch (`transition.pickup_approach`) and `duration = cellEnd - start`
     (`transition.pickup_end`).
   - No random numbers; no note added, removed or reordered beyond these fields; no other cell touched.
3. Compiler hook (`src/mgl/compiler.cpp`, in the ENGINE branch, at MG-760's call site after the cadence loop):
   `const bool transitionCell = options.engineMode == gen::EngineMode::BoundaryAware && category(out1.origin) == "transition";`
   where `category` is `reg.info(id).value().category` (the engine that ran, so an MG-636 fallback counts as itself).
   When `transitionCell`, call `gen::tr::applyBoundaryTransition(out1.notes, in.form, ctx, s0, s1, at.role, in.low, in.high)`
   and do NOT call MG-760's `applyBoundaryClose` (FR-007); MG-760's call keeps its condition otherwise.
   `cadenceChecks` (MG-673 diagnostics) are computed before both steps and are unchanged.
4. Held-out list (FR-009), checked by `heldout_check.cmake` (mirrors MG-760's list plus the seam contract's guard):
   - headers: `analysis/seam_metrics.h`, `theory/checkers_harmony.h`, `analysis/key_estimate.h`;
   - functions: `seamReport`, `seamReportToJson`, `seamMetricIds`, `computeFamilyMetrics`, `computeAllMetrics`,
     `computeExtendedMetrics`, `registryReport`, `classifyCadence`, `checkCadences`, `checkCadencesChordMap`,
     `checkCadencesRealised`, `checkCadencesRealisedWithKey`, `estimateKey`, `estimateKeyWith`, and in tier A also `cadenceMet`;
   - any `"seam.` literal.
   Tier A (the step's own sources: `src/generators/transition_generation.cpp`,
   `include/midigenesis/generators/transition_generation.h`): every pattern, plus no `#include` of any
   `midigenesis/analysis/` header or of `midigenesis/theory/checkers` headers (include-level isolation). Tier B (the
   engine path: `src/mgl/compiler.cpp`, `src/mgl/replay.cpp`, `src/cli/mgl_cli.cpp`, `src/cli/studio_reproduce.cpp`):
   every pattern except `cadenceMet` (MG-673 diagnostic only). `MODE=selftest` writes one planted scratch file per
   pattern under the build tree (WORK) and requires each to be reported with file and pattern, plus a clean file that
   must pass. Existence: every function must be declared in `include/**` or `src/analysis/*.h`.
5. By-construction labels (FR-011) are published in `contracts/boundary-transition.md` only (never in engine-path
   code, which may not hold a `"seam.` literal): `seam.closing_tonic`, `seam.closing_long_note`,
   `seam.density_step` for the MG-766 arm. The frozen seam contract is not edited (its "Labels" section names MG-760
   only; adding MG-766 there is a seam deviation and owner-only, FR-012). Research records the MG-766 labels in the E17
   deviation log (research-owned; reported to the lead, not done here).

## Fixtures and seeds (fixed before implementation)

- R6-004 songs: the 24 `tests/fixtures/r6/main/songs/main-NN.mgl`, seeds 1-3: default-mode and no-option compiles
  byte-identical; boundary-aware output byte-identical to MG-760's boundary-aware output (they hold no transition
  engine; asserted by the test: each song's engine ids are read and none has category `transition`).
- Planted songs in `tests/r6/boundary_transitions/songs/` (4/4, C major, 3 sections of 4 bars, HARMONY declared; compiled with seeds 1, 2 and 3 in both modes):
  `pickup_lead.mgl` (LEAD `tr_register_sweep`, REGISTER C4..C6; arrival chord roots differ per boundary),
  `drum_fill.mgl` (DRUMS `tr_drum_fill`), `cadence_end.mgl` (LEAD `tr_motif_pickup` with a CADENCE AUTHENTIC ending at
  the end of section 1: pickup skipped there, applied at the other boundary), `riser.mgl` (LEAD `riser_build`, 8-bar
  sections), `mixed_leads.mgl` (LEAD `contour_arch` plus LEAD2 `tr_energy_ramp` plus BASS and KEYS: MG-760 close on
  the contour lead only, pickup on the transition lead, BASS and KEYS byte-identical to default).
- Direct unit cases of `applyBoundaryTransition` in the core test: final section unchanged, unknown position
  (`sectionIndex = -1`) unchanged, empty window unchanged, register without an approach tone unchanged, duplicate
  collision takes the next candidate, tie rules (highest-pitch last note; lower candidate pitch), arrival root not in
  the scale (approach = nearest scale pcs around it), fill ramp never lowers a velocity.

## Traceability

| Scenario | Test | Evidence |
|---|---|---|
| US1 1-7 (pickup, arrival root and cadence skip, fill ramp, determinism, default identity, negative cases, other tracks) | core.r6_boundary_transitions | .autonomy/evidence/MG-766/<run>/test-core.log |
| US2 1-4 (flag on compile and reproduce, default equals no flag, JSON engine_mode and equal sha256, unknown value) | cli.r6_engine_mode_transition | .autonomy/evidence/MG-766/<run>/test-cli.log |
| US3 1-3 (no held-out reference, planted references caught, list exists) | governance.r6_boundary_transition_heldout | .autonomy/evidence/MG-766/<run>/test-heldout.log |
| US3 4 (rule set disjoint from the E29 guard set) | core.r6_boundary_transitions | .autonomy/evidence/MG-766/<run>/test-core.log |

Each evidence entry records command, exit code, log sha256 and revision. Regression guard: `core.r6_boundary_melody`,
`governance.r6_boundary_engine_heldout`, `governance.r6_seam_contract_frozen` and the `regression.`/`core.mgl` suites
stay green.

## Assumptions

- MG-760 (EngineMode, `engineModeFromName`, `CompileOptions::engineMode`, `replayPlan(source, seed, mode)`, the CLI
  flag and `engine_mode` JSON field) and MG-885 are on main before implement (research C2 merge order); the build
  slot merges main first and fails fast if `gen::EngineMode` is missing.
- MG-758's `e29HeldOutGuardIds` and `objectiveGuardOverlap` are on main (they are at dca13e5e1).
- "Transition family" = registry category `transition` (eight engines at dca13e5e1); a later engine in that category
  is shaped too.
- `ctx.chordAt(cellEnd)` returns the declared chord at the boundary (the next section's first chord) from the plan's
  HARMONY; no realised-notes labelling is used.
- One-bar window regardless of `window_bars` (spec Edge Cases); the pickup's held note may be short when the
  strategy's last onset is late in the bar (the closing-long-note seam value is by_construction anyway).
- Ticket for E17 design (not this feature): the R6-004 songs hold no transition engine, so the E17 transition arm
  equals the melody arm on them.
- Lead decision (reversible): a third test, `governance.r6_boundary_transition_heldout`, is added beside the two
  ledger tests; the ledger acceptance regex still matches the two ledger tests, the feature regex lists three.

## Known issues

- LOW (analyze L1): the ledger acceptance regex `^(core\.r6_boundary_transitions|cli\.r6_engine_mode_transition)` lists two
  tests; this feature adds `governance.r6_boundary_transition_heldout` as a third (lead decision); the lead may add it
  to the record's acceptance in the next amendment window.
- E17 note (not this feature's scope): the 24 R6-004 songs use no transition-category engine, so on E17's song set
  the MG-766 arm equals the MG-760 arm; E17's transition comparison needs plans with transition tracks (research).
- The frozen seam contract's "Labels for the boundary-aware arms" section names MG-760 only; the MG-766 labels live in
  contracts/boundary-transition.md and research's E17 deviation log, never in the frozen contract (owner-only).
