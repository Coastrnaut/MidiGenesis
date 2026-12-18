# Quickstart: MG-3693

1. Build (agent preset) and run the planted test:
   `ctest --preset agent-ninja-release -R "^governance\.(gate_build_manifest|gate_preset_family_manifest)$"`
   Expected: both pass. The first one plants a Release folder, a build cache, evidence and four drops, and checks the
   block and the four results.
2. Real use, after a gate has passed on commit C and a drop of C exists:
   `cmake -DDROP=C:/GIT/MidiGenesis-tmp/build-proto-<C> -P cmake/drop_match.cmake`
   Expected: `drop-match: match` with the manifest path, or `differs` with each differing file.
