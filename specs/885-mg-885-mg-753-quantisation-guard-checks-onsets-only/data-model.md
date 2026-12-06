# Data model: MG-885

- **QuantisationGuard** (cadence option): `V1` (default; onset and end on an exact PPQ/4 or PPQ/6 grid point) or `V2`
  (onset only, on the grid after the `pre/1` onset snap).
- **Cadence mode report** (`toJson`): unchanged for V1; V2 adds `quantisation_guard: "v2_onset_pre1"` to both the
  realised and chord-map reports. `off_grid_notes` counts notes off-grid under the guard that ran.
- **Seam report** (`mg.seam_report/2`): adds `cadence_quantisation_guard: "v2_onset_pre1"`.
- **Freeze record deviation 2**: date, recorded_utc, reason, old (= deviation 1 new), new (amended contract sha256),
  e17_reference, approved_by ("owner, 2026-12-06: ..."), code (9 files), fixture_reports_sha256.
