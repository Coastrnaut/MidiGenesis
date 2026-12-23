# Quickstart: MG-3004

1. Build `mg_core_tests midigenesis_studio_core` through the build token.
2. `ctest --preset agent-ninja-release -R "^(analysis\.motif_details_(relatives|chosen|occurrences|planted)|backlog\.cap_0234\.ac01_untagged_motif_found_ostinato_not|cli\.studio_melody_motifs_shared)$"` - all pass.
3. `studio melody motifs --input song.mgproj --json`: places carry `loop_bars`; `midigenesis render song.mgproj --out a.wav --loop-bars <loop_bars>` plays a place. With `--params '{"track":"1","start":"1:4.5","start_notes":"5"}'` the `chosen` motif appears ([contract](contracts/motif-details.md)).
