# Quickstart: album sequencing (MG-765)

1. After MG-759 is on main: build `agent-ninja-release` through the build token.
2. `ctest --preset agent-ninja-release -R "^(core\.r6_album_sequence|core\.r6_album_sequence_exact_null|cli\.r6_album_sequence)$"`
   - expect 3 passed: known best orders found; 720 orders for 6 tracks, identical percentiles on rerun; CLI outcomes.
3. By hand: `midigenesis_ws studio album sequence --project P --order-profile none --json`.
