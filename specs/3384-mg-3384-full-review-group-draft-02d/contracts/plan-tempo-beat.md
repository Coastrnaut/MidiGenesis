# Contract: plan JSON field `tempo_beat`

```json
"tempo_beat": {"quarters_per_beat": 1.5, "per_minute": 72, "written": "dotted quarter = 72"}
```

- Written by planToJson only when set (offline plan from a prompt whose first tempo has a non-quarter unit).
- planFromJson: absent means none (old route). Present: an object with the three fields (numbers > 0, quarters_per_beat != 1,
  non-empty text) agreeing with `tempo` as in data-model.md; otherwise the typed error `plan.tempo_beat`.
- The composed song does not read it.
