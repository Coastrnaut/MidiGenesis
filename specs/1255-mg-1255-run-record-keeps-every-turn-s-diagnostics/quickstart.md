# Quickstart (MG-1255)

Build: `cmake --build --preset agent-ninja-release -j 8` (build token, below normal).

Run: `ctest --preset agent-ninja-release -R "^core\.bench_cell_turn_diagnostics$|^test_comparative_real_arms$|benchmark\." -j 8 --timeout 900`

Expected: `bench_cell_turn_diagnostics_check: OK`: a scripted model first answers a plan the engine refuses, then a
valid plan; the cell has 2 turns with the first turn's diagnostics; the JSON round-trips; an offline cell has no
`turns` key; a report without `turns` reads.
