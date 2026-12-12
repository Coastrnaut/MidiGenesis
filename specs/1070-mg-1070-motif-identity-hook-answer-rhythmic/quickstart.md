# Quickstart: MG-1070

1. Build `agent-ninja-release` through the build token (MG-1059 and MG-1054 in the branch).
2. ctest through the test token `-R "^core\.motif_develop|motif_transforms|catalog"` - expect
   `motif_develop_check: OK` and unchanged MG-223 results.
3. Expected: SC-001..SC-004 of spec.md.
