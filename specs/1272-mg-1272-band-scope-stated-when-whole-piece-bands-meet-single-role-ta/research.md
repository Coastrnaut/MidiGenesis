# Research: MG-1272

- Finding: MG-273's calibration set (`syntheticCalibrationSet`) is whole songs; bands are whole-piece distributions.
  The lab's `labComposition` holds one track of the candidate's role. So every calibrated target in a lab cycle is a
  scope mismatch.
- Decision: rule keyed on the origin string (`calibrated:` prefix). Rationale: the origin is already recorded per
  target. Alternative: a scope field in the calibration profile (larger change in analysis; not needed now).
- Decision: MCP `evaluate.metrics`/`evaluate.diagnose` unchanged (pinned schema hashes in the MCP tool catalog fixture,
  in-flight work elsewhere); follow-up.
