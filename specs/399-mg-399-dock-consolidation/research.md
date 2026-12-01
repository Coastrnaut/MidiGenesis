# Research: MG-399 Dock consolidation

Sources S723 (new), S383 (Qt layout state by object name, registered); note docs/round3/research/dock-consolidation.md.

- Decision: one panel per job (providers; AI composer work) with tabs, reusing the existing widgets. Rationale: S723
  (NN/g consistency and standards) - one pattern for the same task inside a product lowers learning cost; two panels
  offering the same account and key-file controls break that. Alternatives: keep four docks (status quo); rewrite one
  new provider panel (duplicates logic, risks losing capabilities).
- Decision: hide a control only after a parity test shows its twin changes the same state; keep look-alikes with
  distinct labels. Rationale: AutoCreator section 4 "no feature removed by hiding docks". Alternative: hide every
  capability-map alias (would remove the per-request token limit and the Compose-with-provider request limit).
- Decision: keep the old dock objects (placeholder content) and redirect commands. Rationale: S383 - Qt layouts and
  existing tests identify docks by object name; classic must stay unchanged. Alternative: delete the old docks in
  studio2 (breaks name lookups and the shared MainWindow construction).
