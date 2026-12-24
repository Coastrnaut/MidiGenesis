# Research: MG-4562

- **Decision**: set the stop under the lock right after the store. **Rationale**: the gate reads `halt` under the same lock (:1097-1100), so no send can start after it.
  **Alternatives**: a separate atomic flag read by the gate (two sources of truth); skipping the after-send read (the spend would be unknown).
- **Decision**: keep MG-3930's priority rule unchanged. **Rationale**: FR-003 of MG-3930 names which codes win. **Alternative**: always overwrite (would hide a weekly stop).
- **Decision**: binary test with a delayed fake usage report. **Rationale**: B13.6 needs the real entry point; the core test alone uses an inner seam.
- Read in the code, not reproduced: collect :1160-1167, record :1383-1389, read :1464-1476, stop :1548-1551; the two-job test at
  tests/core_standalone/factory_run_check.cpp:1093-1112 uses the mock route (no after-send read).
