# Quickstart: check MG-4489

Prerequisites: a Release build of `mg_studio_tests` in the slot the lead names.

1. `ctest --preset agent-ninja-release -R "^test_mg4489_layered_key_sound$" --output-on-failure` (offscreen): expected pass.
2. Plants: apply `C:/GIT/MidiGenesis-tmp/spec-handover/mg-4489-plant-01-single-roll-asked.patch`, build `mg_studio_tests`, run step 1: red on the layered key case; revert, green. The same for `plant-02-one-common-track`: red on the single-track strip case.
3. With MG-4519's change reverted on the branch, step 1 stays green (SC-004).
