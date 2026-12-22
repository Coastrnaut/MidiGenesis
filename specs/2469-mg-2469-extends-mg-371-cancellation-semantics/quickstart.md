# Quickstart: MG-2469

From the slot root (through the build and test tokens, see group brief):

1. Build: `cmake --build --preset agent-ninja-release -j 5 --target mg2469_cancel_late_check midigenesis_studio`
2. Test: `ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.r8_196\.|test_cancellation)"`

Expected: `backlog.r8_196.ac01` (stale palette refusal), `.ac02` (no late mutation, committed notes kept) and `.ac03`
(late candidate listed, earlier one not) pass; `test_cancellation` and `test_cancellation_sqlite` still pass.
Planted faults (FR-007), each reverted after: paletteRunCheck always nullopt -> ac01 fails; late patch committed to the
draft -> ac02 fails; lateCandidates returns empty -> ac03 fails.
