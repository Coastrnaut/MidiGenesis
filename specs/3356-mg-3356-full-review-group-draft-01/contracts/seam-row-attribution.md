# Contract: seam row attribution (mg.seam_table/1 rows)

`studio lab seam-table --input PLAN.mgl --seeds S --mode M --json` prints the record as before. Each `boundaries[]` row
also carries the seven fields of data-model.md. Example row (fields added by MG-3356 only):

```json
{"pitch_jump_from_track": "Lead A", "pitch_jump_to_track": "Lead B", "pitch_jump_attribution": "reproduced",
 "density_step_track": "Drums", "density_step_track_signed": -3.0, "audition_from_bar": 8, "audition_to_bar": 9}
```

Invariants: when attribution is "reproduced", |pitch(to) - pitch(from)| = pitch_jump_semitones; the per-track changes
sum to density_step_signed. The schema id stays mg.seam_table/1 (fields are added, none removed or changed).
