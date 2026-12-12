# Quickstart: MG-1054 validation

Prerequisites: slot configured with `windows-msvc-ninja`; re-run `cmake --preset windows-msvc-ninja` after adding
`src/analysis/findings.cpp` and `tests/findings.cmake` (regeneration is suppressed).

1. Build through the build token (agent-ninja-release).
2. `ctest --preset agent-ninja-release -R "^core\.findings$"` - expect `findings_check: OK` (AC01..AC06 fixtures, P06
   key fixtures K0/K-flat/K1/K2/K-tie, FB-029 drone, location text, determinism, cap).
3. Parity: `ctest --preset agent-ninja-release -R "brief_adherence|adherence"` - existing adherence tests pass; the
   only expected golden change is the instrument key field (FR-006), updated in the same commit with the reason.
4. Governance: `ctest --preset agent-ninja-release -R "^(governance|docs)\."`.
