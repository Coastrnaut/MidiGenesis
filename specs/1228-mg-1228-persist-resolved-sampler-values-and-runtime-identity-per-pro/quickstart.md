# Quickstart: MG-1228

Build (token wrapper), then `ctest --preset agent-ninja-release -R "^ai\.call_identity$"`: expects
`call_identity_check: OK` (AC-1 read-back after defaults change, AC-2 seven single-field variants and the planted
weights hash, AC-3 cloud-style unavailable reasons, AC-4 written before send, no prompt or key, failing writer sends 0).
