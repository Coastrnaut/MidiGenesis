# Quickstart: check the record

1. Build `mg_evidence` and `mg_evidence_listing_test`.
2. `ctest --preset agent-ninja-release -R "evidence.listing_lineage"`. Expected: every list gives one entry for each file with its own hash, then `lineage_ok`.
3. The tests from before: `-R "lineage|evidence.r7_bundle"`. Expected: the reference record is unchanged.
4. Plants `P5004-1` (always result.json) and `P5004-2` (one name for each run) turn `evidence.listing_lineage` red.
