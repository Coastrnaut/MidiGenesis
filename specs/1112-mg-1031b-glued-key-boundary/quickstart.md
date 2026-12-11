# Quickstart: MG-1031b validation

From the slot root, through the build and test tokens (CLAUDE.md):

1. Build `mg_core_tests` (agent-ninja-release).
2. `ctest --preset agent-ninja-release -R "^core\.(secret_scan_|redaction_parity|leak_check)"`: all pass; the glued
   golden rows (planted fake keys) are replaced with their prefix kept, the kept words are unchanged, the new adversarial
   inputs finish within the limit.
3. Re-run the searches in `evidence/false-positives.md`; the counts match.
