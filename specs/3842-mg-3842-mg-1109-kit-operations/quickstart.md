# Quickstart: MG-3842

Build `mg_evidence mg_oracle_lock mg_core_tests` through the build token, then run through the test token:
`ctest --preset agent-ninja-release -R "^(evidence\.r8_kit_scoped_.*|evolution\.scoped_request|evidence\.r8_kit_.*|governance\.(interface_index|r6_test_honesty))$"`.
Expected: every test passes; each scoped driver prints its spy counts with `sent=0`.

## Evidence

(filled at implement)
