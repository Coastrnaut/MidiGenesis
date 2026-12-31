# Quickstart: MG-4019

1. Build `mg_core_tests` and `midigenesis`.
2. `ctest --preset agent-ninja-release -R "^(backlog\.cap_0052\.ac02_show_cost_valid_output|cli\.cap_0052_factory_song_cost|backlog\.r8_081\.ac0[12]|backlog\.cap_0090\.ac01_measure_retrie_accepted_song_cost|cli\.cap_0090_factory_accepted_cost)$" -j 8`:
   all pass. No test sends anything or starts another program.
3. By hand on a finished run folder: `midigenesis factory song-cost --run DIR`, then `midigenesis factory accepted-cost --run DIR`:
   both show the same total. The text is described in [contracts/song-cost.md](contracts/song-cost.md).
