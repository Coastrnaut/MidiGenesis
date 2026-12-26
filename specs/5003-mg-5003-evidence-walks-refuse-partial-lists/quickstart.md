# Quickstart: check the walks

1. Build `mg_evidence` and `mg_evidence_listing_test`.
2. `ctest --preset agent-ninja-release -R "evidence.listing_"`. Expected: all pass; each walk gives its fixed hash without a fault and names `sub/deep` with one.
3. The tests from before: `-R "^evidence\\.|lineage|release"`. Expected: no change.
4. Plants `P4089-1`, `P5003-1` and `P5003-2` turn `evidence.listing_walks` red.
