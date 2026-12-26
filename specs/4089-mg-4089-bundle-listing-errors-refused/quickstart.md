# Quickstart: check the refusal

1. Build `mg_evidence` and `mg_evidence_listing_test`.
2. `ctest --preset agent-ninja-release -R "evidence.listing_"`. Expected: all pass. `listing_denied` takes away the right to list a folder of its own in the build tree and gives it back; it fails if the account can list the folder anyway.
3. The tests from before: `-R "evidence.r7_bundle|lineage|run_all|kit_rec"`. Expected: no change.
4. Plants `P4089-1` to `P4089-3`: each turns the test named in tasks.md red.
