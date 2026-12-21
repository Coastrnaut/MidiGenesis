# Tasks: Genre catalogue blocks and energy entry (MG-2964)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/blocks-and-energy-entry.md

## Phase 1: Setup

- [X] T001 Register `core.genre_profiles.blocks_and_energy_entry` (program genre_blocks_energy_check, TIMEOUT 600) beside core.genre_presets in tests/core/CMakeLists.txt

## Phase 2: User Story 1 - Catalogue make-up (P1)

- [X] T002 [US1] Write the block check over an id/family/historical/bands list ("historical 0/10, mg250 10/42, mg635 52/5, mg3743 57/2; total 59"; first 57 = MG-635 catalogue) and run it on genreProfiles() in tests/core_standalone/genre_blocks_energy_check.cpp
- [X] T003 [US1] Check the MG-635 ids, family popular and descriptorHamming >= 4 against every other profile in tests/core_standalone/genre_blocks_energy_check.cpp
- [X] T004 [US1] Planted lists (one removed, a duplicated id, an MG-635 profile of another family) must each be rejected in tests/core_standalone/genre_blocks_energy_check.cpp

## Phase 3: User Story 2 - Energy entry (P1)

- [X] T005 [US2] For each profile compose profileRequest(p, 1); for each role with minEnergy > 0 find its track by name and require "rests where section energy < minimum energy" and a first entry at or above it (60-tick tolerance) in tests/core_standalone/genre_blocks_energy_check.cpp
- [X] T006 [US2] Theme exemption recomputed from the theme-section rule; planted notes (a note in a low-energy section; a first entry before the threshold; a theme-track note outside the theme sections) must be rejected in tests/core_standalone/genre_blocks_energy_check.cpp

## Phase 4: Polish

- [X] T007 Build mg_core_tests, run `ctest -R "^core\.genre_(presets|profiles\.blocks_and_energy_entry)$"`, record the measured counts in research.md; confirm no product file or golden changed

## Dependencies

T001 first; US1 and US2 are independent.

## Implementation notes

- Measured counts in research.md (final run). No product file, song or golden changed.
- Open point for the lead: the theme recurrence ignores the theme track's minimum energy (19 sections in 17 profiles).
