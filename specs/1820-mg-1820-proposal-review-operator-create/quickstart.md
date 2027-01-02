# Quickstart: MG-1820

Build mg_core_tests, then:
`ctest --preset agent-ninja-release -R "^(backlog\.cap_0319\.ac01_ship_promoted_lab_preset_after_owner|catalog\.discovery_lab_negative)$"`

Expected: 2 tests, all passed.
