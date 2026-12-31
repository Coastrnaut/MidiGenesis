# Quickstart: check MG-4519

Prerequisites: a Release build of `mg_studio_tests` in the slot the lead names; MG-4489 written first on the branch.

1. `ctest --preset agent-ninja-release -R "^test_mg4519_follow_active_track$" --output-on-failure` (offscreen): pass.
2. Plants 01, 02 and 03 (`C:/GIT/MidiGenesis-tmp/spec-handover/mg-4519-plant-0N-*.patch`): each red on its own case, green after revert.
3. `test_mg4489_layered_key_sound` stays green with this change reverted (MG-4489's SC-004).
