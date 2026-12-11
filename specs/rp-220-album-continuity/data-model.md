# Data model: Album continuity (RP-220)

- **Measure**: id (A1-A6, H1), origin (IDEA-24 / row 23), declared field, realised field, rule, pass case, fail case,
  status (`valid` / `invalid (fixture check failed)` / `not_run (reason)`).
- **Fixture case**: id (FX-A1-P, FX-A1-F, ... FX-H1-F), MG-1161 schema version, planted property, expected label,
  sha256 (at run).
- **Row**: measure, input (fixture case or album output with build and arm), unit (track or seam or pair), label
  (`holds`, `violated (where)`, `not_applicable (not declared)`, `not_run (reason)`).
- State: protocol committed (sha) → fixture rows → measure status → album rows (valid measures only).
