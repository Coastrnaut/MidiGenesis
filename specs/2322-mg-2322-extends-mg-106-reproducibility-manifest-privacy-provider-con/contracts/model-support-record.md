# Contract: model support record and reproduce answers (MG-2322)

## Record (`mg.model_support/1`)

```json
{"schema": "mg.model_support/1", "provider": "claude", "provider_kind": "claude", "model": "<requested id>",
 "served_models": ["<id>"], "real_calls": 2, "mock_calls": 0, "hints": "recorded",
 "facts": [
  {"name": "tool_use", "value": true, "basis": "observed", "source": "recorded calls", "observed_calls": 1,
   "expected": {"value": true, "basis": "assumed"}},
  {"name": "structured_output", "value": true, "basis": "declared", "source": "model metadata"},
  {"name": "system_prompt", "value": true, "basis": "assumed", "source": "provider kind default"},
  {"name": "streaming", "value": false, "basis": "assumed", "source": "provider kind default"},
  {"name": "max_output_tokens", "value": 64000, "basis": "declared", "source": "model metadata"},
  {"name": "context_tokens", "value": null, "basis": "unknown", "source": ""},
  {"name": "reasoning", "value": null, "basis": "unknown", "source": ""},
  {"name": "effort_levels", "value": null, "basis": "unknown", "source": ""},
  {"name": "served_model", "value": "<id>", "basis": "observed", "source": "recorded calls", "observed_calls": 2,
   "expected": {"value": "<requested id>", "basis": "requested"}}]}
```

- Facts always in this order, all nine present. `basis` ∈ declared | assumed | observed | conflict | unknown.
- `observed` and `conflict` entries add `"expected": {"value": ..., "basis": "declared" | "assumed" | "unknown"}`
  (the value before the observation); for served_model `expected` is `{"value": <requested id>, "basis": "requested"}`
  (`requested` appears only there). `hints` is
  "not recorded" in manifests (no model metadata is stored per call).
- Offline provider: every fact `{"value": "none", "basis": "declared", "source": "offline provider"}`.
- No other members; no prompt, answer, header, host, path, request id, credential or e-mail.

## Session audit (`midigenesis.session-audit`)
- New member `model_support`: array of records (sorted by provider, then model), written beside
  `capability_fingerprints`. `auditFromJson` ignores it (older audits without it read unchanged). The audit format
  version stays as it is (the member is additive and optional).

## Manifest (`midigenesis.reproducibility`, generation_settings.json)
- `modelRequest.support`: one record, present only when the plan origin's audit row is readable in the workspace.
  Absent otherwise; every other member and its bytes unchanged.

## `midigenesis reproduce FILE` (unchanged behaviour, now asserted)

| Case | Output starts with | Exit |
|------|--------------------|------|
| deterministic bundle, unchanged | `identical:` | 0 |
| recorded MIDI hash changed (file list updated) | `not reproduced: MIDI differs` | 5 |
| a listed bundle file changed | `[bundle.changed]` | 4 |
| engines include `llm:` | `not reproduced: neural/LLM or mock engines are nondeterministic` | 5 |
| path missing | error text | 3 |

docs/cli/README.md, reproduce section: song level = this command (canonical MIDI SHA-256); binary level = the manual
two-clean-builds job (MG-1012/MG-3064, cmake/repro_manifest.cmake), not run by this command, CTest or the gate.
