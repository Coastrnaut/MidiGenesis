# Tasks: Low-energy order profile for the album sequence (MG-1423)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/album-sequence-low-energy.md
**Tests**: requested (AC-3 names `cli.studio.album_low_energy_profile`).

## Phase 1: Setup

- [ ] T001 Add mode `lowenergy:album_low_energy_profile` to the G147 foreach in tests/core/CMakeLists.txt and a sorted row for `cli.studio.album_low_energy_profile` in tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 2: Foundational (core, Qt-free)

- [ ] T002 Add include/midigenesis/composer/album_low_energy.h and src/composer/album_low_energy.cpp: `kLowEnergyProfileName = "low-energy-v1"` (not a `kOrderProfile*` constant, not in album.h), `LowEnergyPlan lowEnergyPlan(readings)` (low set = ceil(n/3) lowest `TrackReadings::energy`, ties by album position; zone = ceil(n/3)), `lowEnergyBreaks(plan, order)` (low-set songs at positions < zone), `lowEnergyJson(plan, ids, readings, order)` (profile, low_set [{id, energy}], opener_zone, positions [{id, position}], breaks, keeps_away, statement)

## Phase 3: User Story 1 - Keep the quiet songs away from the opening (P1)

- [ ] T003 [US1] In src/cli/studio/studio_album_sequence.cpp accept `low-energy-v1` (description and unknown-profile message list it), score orders with breaks x kUserProfileWeight, set `sequence.profile`, add `low_energy` (only with at least two measured tracks); refuse with --profile-file as today; other profiles unchanged
- [ ] T004 [US1] Mode `lowenergy` in tests/cli/studio/album_g147/album_g147_check.cpp: three songs whose planned ENERGY (0.2, 0.9, 0.5) puts the lowest first in album order; the proposal does not open with it, checked from the result's own energies; swapped energies (album with the order 0.9, 0.2, 0.5 rearranged) move the low set and the proposal; a planted result that opens with the low song is rejected by the same check; `album sequence` without a profile and with rise-v1 byte-identical with the stored album; album head unchanged
- [ ] T005 [US1] Build mg_core_tests (and the generator programs) through the build token; run `cli.studio.album_low_energy_profile` and the existing album sequence tests (cli.r6_album_sequence, core.r6_album_sequence, core.r6_album_sequence_exact_null, cli.studio.album_sequence_user_profile), which pin the output without the profile

## Phase 4: Polish

- [ ] T006 Regenerate catalogues with cmake/regen_generated.cmake and check the interface index (0 defects); run governance.r6_order_profiles_frozen

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006.

## Implementation Strategy

One story: core plan and breaks, then the command option and its test.
