# Research: MG-1933

- Decision: a new script test instead of re-registering tests/r6/paper/drift/drift.cpp. Rationale: Phase 2 D3 retired
  the r6 drift registrations as historical; the AC needs only the marker assertions, which a short script proves with
  the same CLI. Alternative: revive r6_drift (rejected: brings back the 40-position study and its golden).
- Decision: DRF-030 does not judge real markers. Rationale: the rendered tables of record come from run results in
  MidiGenesis-out, which CTest must not read. Alternative: fail when real markers exist (rejected: blocks research).
- Decision: `report_lines` as a separate field. Rationale: keeps `lines` meaning "manuscript lines" for the oracle
  equivalence (MG-663 fixtures have no technical report). Alternative: a `file` per line (rejected: changes every row).
- Measured 2026-12-21: the real manuscript has 0 r6 markers (`mg_evidence tables drift` → clean, the no-marker warning).
