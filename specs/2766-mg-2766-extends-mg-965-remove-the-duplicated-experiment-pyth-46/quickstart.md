# Quickstart: MG-2766

`ctest --preset agent-ninja-release -R "^backlog\.r8_493\.ac0[12]$"` (through the test token): ac01 prints
`input builders: OK (5 builders, 42 scripts ordered, 7 planted rejected)`; ac02 prints the MG-2765 wording-note OK.

## Converge (2026-12-12, by reading only; no test or check program was run)

FR-001..007 and SC-001..003 are present: 0 new findings, no task appended. The five scripts were measured by hand: 119,
118, 69, 120 and 110 lines, naming MG-930..934 in order. T006 stays open: run deferred.
`backlog.r8_493.ac02` fails until the lead records the MG-965 note (MG-2765 T002).
