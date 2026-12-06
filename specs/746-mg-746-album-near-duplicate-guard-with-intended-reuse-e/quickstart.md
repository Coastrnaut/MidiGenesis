# Quickstart: album near-duplicate guard (MG-746)

1. Build: `cmake --build --preset agent-ninja-release` (through the build token).
2. Tests: `ctest --preset agent-ninja-release -R "^(core\.r6_album_dup_guard|core\.r6_album_dup_mask|cli\.r6_album_duplicates)$"`
   - expect 3 passed: planted copies flagged on pair and span, unplanted and motif-only pairs clear, CLI outcomes and
     exit codes, source check.
3. By hand: `midigenesis_ws studio album duplicates --project P --json` on a project with an album; read
   `result.outcome` and `result.report.pairs[*].flags`.
