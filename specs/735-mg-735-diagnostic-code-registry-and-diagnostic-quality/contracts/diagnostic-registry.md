# Contract: MGL diagnostic registry and census (MG-735)

- `docs/mgl/grammar/diagnostics.json`: `{"schema": "midigenesis.mgl.diagnostics.v1", "count": N, "codes": [{"code",
  "stage", "severity", "hint", "rule", "template", "example" | "unreachable"}...]}` sorted by code, `dump(2)`, LF.
  Regenerate: `mg_core_tests r6_mgl_diag_registry_fresh ROOT --write`.
- `docs/lab/engineering/rounds/round6/mgl-diagnostic-quality.md`: generated census table (per stage, per code, warnings
  and notes, unreachable, unreached, disagreements). Regenerate: `mg_core_tests r6_mgl_diag_quality ROOT --write`.
- Test outputs end with `<program>: OK` on success; failures print `FAIL: <reason>` and exit 1.
- No change to any diagnostic code, message, hint, CLI output or exit code.
