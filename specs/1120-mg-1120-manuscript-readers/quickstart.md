# Quickstart: MG-1120 validation (own build tree)

1. `ctest -R "^governance\.r6_drift_(clean|planted|unmarked)$"` -> pass on the real manuscript and on the appendix-free fixture; counts equal base-results.json.
2. `ctest -R "^governance\.r6_tables_(render|deterministic|all_outcomes)$"` -> pass; rendered bytes equal.
3. `ctest -R "^governance\.r8_manuscript_markers$"` -> pass (clean) and the planted case reports the appendix marker.
