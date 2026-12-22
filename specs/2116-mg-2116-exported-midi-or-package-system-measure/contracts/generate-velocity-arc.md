# Contract: `midigenesis generate --velocity-arc phrase|section`

- Absent or `phrase`: output byte-identical to today; no `velocityArc` key stored.
- `section`: each section's arc starts soft at its first bar; the generation report lists "velocity arc: per section";
  the stored request has `"velocityArc": "section"`.
- Any other value: exit 2, code `cli.bad_velocity_arc`, message naming `phrase` and `section`.
- Drum tracks and locked notes: unchanged. `humanize` off: no effect.
