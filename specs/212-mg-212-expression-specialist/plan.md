# Implementation Plan: MG-212 Expression specialist

**Branch**: `worktree-agent-a5a5dbbd49e42b48b` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

This feature adds `include/midigenesis/orchestration/expression_specialist.h` and the Qt-free
`src/orchestration/expression_specialist.cpp`, reusing:

- `specialist_util`;
- the MG-211 instrument resolution (`resolveInstrument`), for supported articulations;
- the MG-155 exact note directives (`mgl::PatchStmt`), compiled through `mgl::compile` over the current score.

The work is split as follows:

- **Profiling**: `profileTrackSection(composition, track, section)` computes onsets, velocity statistics, clipping,
  articulation counts, and velocity and timing jitter with the reversal rule from the spec Clarifications. The review
  and the candidate checks both use it.
- **Review**: `analyseExpression(snapshot, options, ctx)` profiles every pitched track and section and emits findings.
- **Shaping**: `shapeNotes(...)` (internal, pure) applies one shape to the notes of the shaped runs:
  - velocity curves around the mean;
  - a quadratic delay in the last shaped bar;
  - articulation by duration.
- **Plan revision**: `patchesFor(...)` turns each run into a `PatchStmt`. It clears the notes, then writes one `note`
  per shaped note, with position and length encoded exactly at the plan PPQ (power-of-two or tuplet note values) and
  the pitch as a name.
- **Dry run**: `detail::planDryRun(base, plan, seed)` is a new private helper in `specialist_util`. It compiles a
  revised plan over the base score, as MG-202 staging does, and checks the lock invariant.
- **Proposal**: `proposeExpression(snapshot, request, ctx)` validates the request, computes the runs, then shapes,
  patches and dry-runs each candidate. A candidate is kept only when all of these hold:
  - the bounds are respected;
  - notes outside the runs are unchanged and the intended notes appear inside them;
  - velocity shapes leave no jitter finding;
  - the jitter of the property the shape changes does not increase;
  - the candidate is not empty.

  It then ranks the kept candidates.
- `expressionProposal(snapshot, candidate)` returns an MG-202 `PlanRevision` request authored by
  `expression_specialist`, with the score's seed.
- `builtinRoleProfiles()` gains `expression_specialist`.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX

**Primary Dependencies**: mg_core only: MG-202 state, MG-203 role contract, MGL compiler and patches (MG-155/157), MG-211 instrument resolution, `specialist_util`

**Storage**: none

**Testing**: QtTest `test_orch_expression` with these fixtures and checks:

- **Planned fixture**: inline original MGL plans with sections A and B of 4 bars, a LEAD melody (`contour_arch`) and a
  PAD.
- **Hand-built track profiles**:
  - jittery velocities;
  - early/late timing alternation;
  - a smooth crescendo;
  - an accent pattern;
  - a flat phrase;
  - a clipped velocity.
- **Independent oracle in the test**:
  - recomputes the reversal-based jitter from note lists;
  - checks the velocity bound against the pre-shaping mean, and the timing shift;
  - checks that pitch and order are unchanged.
- **Other checks**: lock scenarios, a mock provider, and a standalone step.

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: at most 6 candidates, one compile each

**Constraints**: deterministic; no seed; no Qt, no transport

**Scale/Scope**: 1 header, 1 source, 1 helper addition, 1 suite, 1 standalone step, docs

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass: no randomness; seed-independent |
| III Modular engines, safe integrations | Pass: edits through MGL exact note directives and the compiler; no generator code changed |
| IV MIDI correctness | Pass: velocities 1..127, exact tick positions, no same-pitch overlaps |
| V Test-first | Pass: red build at `.autonomy/evidence/MG-212/red-phase-build.log` |
| VI Honest quality | Pass: rule-based shaping, no perceptual claim |
| VII Provenance | Pass: S026, S027 cited |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/expression_specialist.h  # new
src/orchestration/expression_specialist.cpp                # new
src/orchestration/specialist_util.h/.cpp                   # + planDryRun
src/orchestration/role.cpp                                 # + expression_specialist profile
tests/unit/test_orch_expression.cpp                        # new
tests/core_standalone/orchestration_check.cpp              # + expression step
docs/orchestration/expression-specialist.md                # new
docs/research/round2-musical-intelligence.md               # + MG-212 note
```

## Complexity Tracking

| Choice | Why needed | Simpler alternative rejected because |
|---|---|---|
| Plan revision with exact note directives instead of an MGL transaction | Transactions can only regenerate, transpose or offset a whole track; per-note velocity, timing and articulation need exact directives | A track-wide velocity offset cannot express a curve, and regenerating would change pitches |
