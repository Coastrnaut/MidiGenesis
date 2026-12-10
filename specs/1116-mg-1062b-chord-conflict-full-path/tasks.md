# Tasks: Chord-conflict refusal proven through the full regeneration path (MG-1062b)

**Input**: `specs/1116-mg-1062b-chord-conflict-full-path/` (spec.md, plan.md, research.md, data-model.md, contracts/, quickstart.md)

**Tests**: the feature is a test fixture (FR-002..FR-005, FR-008); the test is written before the seam.

## Phase 1: Setup

- [ ] T001 Confirm the slot's Release build (agent-ninja-release, through the build token) is current on the branch head

## Phase 2: Foundational

(none)

## Phase 3: User Story 1 - The chord-conflict refusal is proven end to end (P1)

**Goal**: a deterministic request through selective regeneration hits the final-beat chord refusal; the song is unchanged.

**Independent test**: `core.motif_continuity` passes and prints the full-path refusal and the control pitch 62.

- [ ] T002 [US1] In `tests/core_standalone/motif_continuity_check.cpp` add a local `gen::GeneratorRegistry` with strategy `test_final_beat_64` (roles Lead, category `test`, no params, output per data-model.md: "note 1: start = region start, duration 480, pitch 64, velocity 90; note 2: start = region end - 480, duration 480, pitch 64, velocity 90", no seed use) and the three requests of data-model.md (conflict [63,66], control [60,67], unknown strategy) through `regenerateRegion(c, spec, registry)` with the context arm and motif off; assert code, message parts `chord G` and `[63,66]`, equal `canonicalEventHash` and `projectText` before/after for both refusals, and pitch 62 on the note starting at `b - 480` in the control
- [ ] T003 [US1] Declare `Result<RegenReport> regenerateRegion(Composition& c, const RegenSpec& spec, const gen::GeneratorRegistry& registry)` in `include/midigenesis/generators/edit.h` with a comment (MG-1062b, internal seam, same rules; the two-argument form uses the built-in catalog)
- [ ] T004 [US1] In `src/generators/edit.cpp` make the body take `registry` instead of `GeneratorRegistry::builtin()` and add the two-argument form forwarding `gen::GeneratorRegistry::builtin()` (contracts/regenerate-region-registry.md)
- [ ] T005 [US1] Build through the build token; run `core.motif_continuity` through the test token and confirm the conflict refusal, the unchanged song and the control (record output in `specs/1116-mg-1062b-chord-conflict-full-path/evidence/targeted-tests.md`)

## Phase 4: Polish

- [ ] T006 Run through the test token `motif_continuity|region_context|variant_jobs|r8_kit_regen_arms|r8_kit_ops_parity`, the area `core\.(edit|regen|selective)|cli\..*regen` and `^(governance|docs)\.`; record results in `specs/1116-mg-1062b-chord-conflict-full-path/evidence/targeted-tests.md` (FR-007, SC-003)
- [ ] T007 `git grep -n test_final_beat_64` shows the strategy only in `tests/core_standalone/motif_continuity_check.cpp` and this feature's specs folder (SC-004, FR-006)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006/T007. T006 and T007 are independent.

## Implementation strategy

Single story: test (T002), seam (T003-T004), verify (T005-T007).
