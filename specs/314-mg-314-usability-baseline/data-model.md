# Data model: MG-314 Usability baseline

## Raw tool output (one tool invocation = `runs` repetitions)

```text
{
  "tool": "ux_baseline", "schema": 1, "runs": N,
  "environment": { "qt_version", "platform", "compiler", "build_type", "cpu", "logical_cores", "os" },
  "plans": [ Plan ], "probes": [ Probe ]
}
Plan  = { "journey": "J1".."J6", "level": "novice"|"experienced", "outcome": "completed"|"not_possible"|"script_error",
          "evidence": text, "steps": [Step], "totals": Counts, "setup_ms": [int], "elapsed_ms": [int],
          "assists": int, "errors": [text] }
Step  = { "id": "N1"|"E1"..., "refs": [inventory id], "method", "primary": bool, "counts": Counts,
          "gestures": "PBBKK...", "discoverability": { "visible", "via_menu", "hidden", "accessible_name", "shortcut" },
          "assist": text|"" }
Counts = { "clicks", "points", "button_presses", "command_keys", "text_keys", "klm_keys", "dialogs", "steps", "primary" }
Probe = { "id": "J1-F5"..., "action", "observed", "reproduced": bool }
```

Validation: counts are identical across the N runs of one invocation (otherwise `script_error`); `outcome`
of every plan is the same across runs.

## Published baseline (docs/round3/ux/usability-baseline.json)

Raw output plus: `label` = "automated measurement - not user research", `feature` = "MG-314",
`environment.source_revision`, `environment.date`, per plan `timing` = {samples, min, median, max, stdev},
`setup_timing`, `klm` = {seconds, operators{M,P,B,K,H}}, top-level `klm_constants` with source ids,
`ceilings` = {plan_run_ms: 30000, check_total_s: 120}, `targets` (AutoCreator section 7 rows with measured
primary counts).

Identity: plan key = `journey/level`; probe key = `id`. Step key = plan key + step id.
