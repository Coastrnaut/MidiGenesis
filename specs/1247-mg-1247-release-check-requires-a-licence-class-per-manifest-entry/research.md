# Research: MG-1247

- Decision: classify files at assembly by a fixed path rule (audio extension, `model-outputs/` folder, else code_mit).
  Rationale: deterministic and reviewable; today's release holds only project-written files. Rejected: reading a
  per-entry licence from each experiment result (no such field exists; would need every entry changed).
- Decision: keep evidence.py unchanged and declare the difference. Rationale: it is the pinned oracle (MG-915,
  MG-1083c3); changing it needs a new oracle run. The harness normalisation is narrow (one manifest key, one README
  section, licence_* defects, one report key).
- Decision: defects, not a new exit code. Rationale: every release check finding is a defect with outcome `defects`
  (MG-955); a release with defects is not verified.
