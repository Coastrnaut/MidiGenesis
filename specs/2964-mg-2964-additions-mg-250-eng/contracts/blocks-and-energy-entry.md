# Contract: core.genre_profiles.blocks_and_energy_entry (MG-2964)

Command: `mg_core_tests genre_blocks_energy_check`

- Prints each block (name, first index, count) and per profile the thresholded roles checked and where each entered.
- Exit 0 with `genre_blocks_energy_check: OK (59 profiles in 4 blocks, <n> thresholded roles, 6 planted faults rejected)` (the line also counts never-reached roles, shared names and declared theme statements)
  only when the blocks hold (FR-001, FR-002), every planted list is rejected (FR-003), every thresholded role of every
  default song rests below and enters at or above its threshold (FR-004), and all three planted notes are rejected (FR-005). The theme track may sound below its threshold only in a theme section
  (spec Clarifications).
