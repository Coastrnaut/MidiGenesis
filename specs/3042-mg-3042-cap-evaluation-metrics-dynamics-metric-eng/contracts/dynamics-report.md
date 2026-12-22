# Contract: `dynamics` in `midigenesis analyze` (schema mg.dynamics_report/1)

Shown in the normal output when the song has a part with notes; never with `--all`. Read-only; no CHART, range, score or gate reads it.

```json
"dynamics": {
  "schema": "mg.dynamics_report/1",
  "about": "swell: what carries a steady rise or fall of at least 16 over 3 or more bars (velocity, controller 7/11, both, none); accent_steps: notes at least 12 louder than the previous note of the same part",
  "parts": [{"part": "Strings", "role": "strings", "notes": 16, "mean_velocity": 80, "swell": "controller",
             "velocity_readings": 4, "controller_readings": 4, "accent_steps": 0}],
  "left_out": [],
  "levels": {
    "within_role": [{"role": "guitar", "parts": [{"part": "Gtr 1", "mean_velocity": 70}, {"part": "Gtr 2", "mean_velocity": 90}], "spread": 20}],
    "cross_role": [{"role": "bass", "mean_velocity": 100}, {"role": "guitar", "mean_velocity": 80}],
    "cross_role_spread": 20
  }
}
```
