# Data model: MG-4172

No new stored data. Outputs only:

- **Command result** (`mg.form_review/1`): `schema`, `branch` (string), `revision` (the reviewed version id),
  `review` (exactly `formReviewToJson` of the library review), `text` (the reading aid of spec Clarifications).
- **MCP result** (`score.form`): `revision`, `candidate` (boolean), `review` (as above).
- **review** (MG-214, unchanged): sections (label, bar, bars, energy, density, similarities, role, reference, letter,
  exact return), scheme, climax, constraints, findings (code, severity, bar, section, tracks, explanation), metrics,
  summary, commentary, provenance, error.
