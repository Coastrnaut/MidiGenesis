# Research: MG-1204

- **Decision**: shard by case index modulo 4 (round robin). **Rationale**: the cases differ in cost (project cases,
  refusal cases, the hazard units); round robin spreads them evenly without a cost table. **Alternatives**: contiguous
  ranges (uneven: the project-heavy catalog commands cluster), cost-balanced lists (need a maintained cost table).
- **Decision**: PROCESSORS 6 instead of RUN_SERIAL. **Rationale**: the shared resource is CPU (MG-1200 ×20 runs: both
  checks passed several times beside 24 busy slots, then hit 900 s). Reserving 6 of the -j 24 slots keeps neighbours
  away without stopping the suite. **Alternatives**: a named RESOURCE_LOCK between the two (would serialise them with
  each other and still face full load); a longer timeout (FR-007 forbids it).
- **Decision**: QTRY_COMPARE in test_review_hub's restart and Ctrl+5 tests, and settle() delivering posted events first.
  **Rationale**: the one failure read the section after a fixed five event rounds; a queued workspace or section change
  can land later under load. QTRY waits up to 5 s for the expected value and passes as soon as it holds. **Alternatives**:
  QSignalSpy on a section-changed signal (the hub has no single signal for both the section and the stored value);
  qWait with a fixed delay (a fixed wait again).
- **Decision**: COST = a quarter of the unsharded gate time (parity 80, replay 60). **Rationale**: ctest starts
  high-cost tests first. The value is corrected from the gate manifests.
