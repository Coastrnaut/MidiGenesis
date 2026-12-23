# Data model: MG-3923

No new format. Marks of MG-2723 (include/midigenesis/midi/plan_marks.h):
- `mg:section {"bars","energy","label","tension","type"}` on track 0 at the section's start tick;
- `mg:motif {"degrees","durations","id","provenance"}` on track 0 at tick 0;
- `mg:motif_note {"motif","pitch"}` on part tracks.
Round-trip equality: Section label, type, startBar, bars, energy, tension (locked is not carried); MotifDef equal.
