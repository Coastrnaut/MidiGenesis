# Data model: MG-551 Performance gate

- **Gate manifest** (`docs/round3/performance/gate-manifest.json`): baseline_host {cpu, logical_processors,
  physical_memory_bytes}; reference_host (text); reports {name: {file, baseline_file, bench, args, quick_args, platform, timeout_s, baseline_settings}}
  (a run whose platform, OpenGL renderer, session or autosave settings differ from baseline_settings is "different
  settings" and never counted as a regression); metrics [{id, report, selector
  {rows, match, field}, unit, kind time|memory, baseline, target_ms?, render_path?}]; blockers [text].
- **Gate summary** (`gate.json`, schema `mg.performance.gate.v1`): run, hosts {report: host}, loads, reference_host,
  metrics [{id, value | status "not measured" + reason, baseline, regressed, comparison, target?, host}], regressions,
  missing, blockers, complete.
- **Run folder** `.autonomy/evidence/MG-551/run-<UTC>/`: reports, logs, commands.txt, revision.txt, gate.json, gate.md.
