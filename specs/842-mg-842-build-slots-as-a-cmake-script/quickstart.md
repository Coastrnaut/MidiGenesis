# Quickstart: Build slots as a CMake script (MG-842)

Prerequisites: configured Release tree (`cmake --preset windows-msvc`).

1. Tests: `ctest --preset windows-msvc-release -R "^(governance\.r6_agent_slot_cmake|governance\.r6_agent_slot_refusals)$"`
   -> 2/2 pass (scratch repositories under build/windows-msvc/tests/governance/; real slots untouched).
2. Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_agent_slot_cmake|governance\.r6_agent_slot_refusals)"`
   -> Total Tests: 2.
3. Parity (Git Bash, throwaway, needs PowerShell): `bash .autonomy/evidence/MG-842/parity-harness.sh <scratch dir>`
   -> `parity: OK` and an empty diff apart from the CORE line; see contracts/agent-slot-cli.md for the mapping.
4. Manual use (lead, after the switch in .autonomy/evidence/MG-842/switch.md):
   `cmake -DSLOT=2 -DBRANCH=feat/mg-900-x -P cmake/agent_slot.cmake`, `cmake -DSLOT=2 -DACTION=release -P cmake/agent_slot.cmake`,
   `cmake -DACTION=list -P cmake/agent_slot.cmake`.
