# Data model: MG-862 (R6-280)

- **Registry export** (docs/metrics/metric-registry.json): `schema`, `metrics[]` with `id`, `family`, `card`
  {construct, evidence_status, reference, known_failure_modes, interpretation}. Valid card rules: spec FR-001/plan.
- **Role tool table** (`role_tool_use_check --json`): `schema`, `version`, `roles[]` with `role`, `kind`
  (planning / generation / analysis / offline), `tools[]` {tool, availability (both / session / workspace), class,
  source}.
- **REAPER run directory**: `inputs/manifest.json` {files: name -> sha256, smf_export_version?}, `inputs/<name>.mid`,
  `reports/<stem>.json` {track_count, tracks[] {name, items[] {is_midi, end_qn, midi{...}}}, tempo_timesig_markers[],
  project_markers[]}, `comparison.json` {files, smf_export_version, known_findings}.
- **Ableton run directory**: `inputs.json` {inputs_dir}, the inputs folder's manifest.json, `reports/<stem>.json`
  {modes: mode -> {error?, tracks[] {name, clips[] {is_midi_clip, notes[[pitch, start, dur, vel, muted]]}}, before,
  after {tempo, signature}}}, `comparison.json` {files, unreadable, live_behaviours}.
- **Check state** (DAW): agree | info | finding (REAPER v1 only) | live-behaviour (Ableton, empty set) | DIFFER.
- **Parity record** (tests/repo_check/parity/r6-280.json): per check {check, tests[], replaces[], cases[{case, old,
  new: {exit, defects, defects_digest}}]}.
