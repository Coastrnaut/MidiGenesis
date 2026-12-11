# Quickstart: validating MG-1155

1. `ctest --preset windows-msvc-release -R "^ai\.capability_fingerprint$"` passes (equal facts equal, one-fact changes
   differ, unsupported and unknown settings refused with spy 0, changed-in-run stop, scanner clean); see the
   [contract](contracts/capability-fingerprint.md).
2. `ctest -R "^(docs\.audit_fields|core\.provider_ops)$"` passes with the new field.
3. GEN census fixture: byte-equal with and without the feature (once MG-1145 is on the base).
