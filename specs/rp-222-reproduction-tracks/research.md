# Research: Reproduction tracks (RP-222)

- **D1 Legs.** Decision: exactly the REV-13 legs W, A-L1..A-L3, M-L1..M-L3 (order 2026-12-09). Rationale: owner order
  relayed verbatim in REV-13; RP-222 folds RP-H. Alternatives: a separate Track C receipt (rejected: Track C is
  pre-freeze evidence, unchanged in REV-13).
- **D2 Two label layers.** Decision: MG-1162 leg labels (origin, outcome) beside reproduction-rules §4 per-entry
  verdicts, linked by a consistency rule. Rationale: the acceptance needs MG-1162 labels; the rules file already fixes
  per-entry verdicts. Alternatives: replacing §4 verdicts (rejected: rules file is not edited).
- **D3 Failed entries.** Decision: a leg with a failed or not-reproduced entry is flagged `label conflict` if labelled
  exact or tolerance; the gap goes to engineering. Rationale: MG-1162's three outcome labels have no "failed" value.
- **D4 Independence.** Decision: macOS is independent only with its own build log and host record; same team always
  stated. Rationale: alloc-eng MG-1162 "independent macOS only if verified"; REV-13 "same project team".
- **D5 Patched builds.** Decision: origin `patched`, outcome `unavailable`, never same-commit. Rationale: MG-1162 and
  REV-13 §4 ("not reproduced (platform patch needed)").
