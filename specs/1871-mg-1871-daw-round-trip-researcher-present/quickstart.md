# Quickstart: MG-1871

Build `midigenesis_ws` (or `midigenesis_studio_core`) through the build token, then:

```
midigenesis_studio_core studio metrics --input examples/morning_canon.mgl --smf-roundtrip --json
```

Expected: exit 0; `result.smf_roundtrip.changed_count` is 18 on this plan (harmony and cadence metrics become unknown,
because a plain MIDI file carries no chords), and `table` lists all 133 metrics.

Test: `ctest --preset agent-ninja-release -R "^daw\.smf_roundtrip_metrics_table$"` prints
`smf_roundtrip_metrics: OK (133 metrics, 18 changed, planted self-comparison caught)`.
