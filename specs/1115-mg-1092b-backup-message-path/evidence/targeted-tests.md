# Targeted tests: MG-1092b (slot-2, agent-ninja-release, Windows x64, 2026-12-10)

Builds through the build token, tests through the test token (cycle-time rule 2). No provider, no network.

## Test first (T003)

Slot reconfigured (`cmake --preset windows-msvc-ninja`, new MG-1062 kit sources were not yet in the Ninja graph), then
built with the T002 test change and the old product code: rc 0. `core.r8_reliability_write_real`: **failed** as
expected, `FAIL: project save, target is a folder: message names the path`, message
`cannot create backup; original preserved`. The other three cases already named the path.
