# Research (MG-763)

- Decision: located repair needs the error position (Tyen et al. 2024, doi:10.18653/v1/2024.findings-acl.826: LLMs
  correct well when the location is given, poorly when they must find it). The locator supplies the location.
- Decision: a fixed, versioned taxonomy with an explicit `unclassified` bucket, after the multi-agent failure
  taxonomy of Cemri et al. 2025 (doi:10.48550/arXiv.2503.13657), so counts are comparable across arms.
- Decision: bar-level localisation from the song, not from whole-track checks. Rationale: the answer key is exact on
  bars; whole-track chord fit would locate the whole track. Alternative: extend MG-758 checks with bar ranges (rejected:
  changes the loop's evaluation record and E29 inputs).
- Decision: seams are classified but never repaired. Rationale: seam metrics are E29 held-out guards.
