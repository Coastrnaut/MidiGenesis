# Quickstart: MG-4147

Build: `cmake --build --preset agent-ninja-release -j 5 --target mg_studio_tests` (through the build token, -DSLOTS=6).
Run: `ctest --preset agent-ninja-release -R "mg_4147|test_mg4147" -j 8 --timeout 900`.
Expected: Approve records the draft with edited false, Accept part with edited true (AC-1); both commands show draft, role
`bass_specialist`, model `qwen-label` and edited (AC-2); after closing and reattaching the document the command output is
byte-identical (AC-3). Planted faults: no draft on Approve; no draft on partial; fields not printed.
