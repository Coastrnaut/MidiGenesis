# w4-s01 missing and partly-done ideas (C01 literature record)

Pin f91f77541. Source: docs/lab/paper/evidence/literature/C01.json, read in full.

## Brief to plan (generate)
- R-IDEA-20101 (partly done): the older prompt-adherence scorer still passes the key on the declared key; studio adherence already uses the notes-only estimate, so one path disagrees with the other.
- R-IDEA-20102 (partly done): no per-field view pairing brief words with plan targets, and no flag for brief wording with more than one reading; only tempo and metre divergences are announced.
- R-IDEA-20103 (partly done): plan-field accuracy is ledgered (MG-783, MG-812 pending); whether correcting the plan raises delivered adherence has no id.
- R-IDEA-20115 (missing): tempo stated in another beat unit (eighth, dotted quarter) is not read; the same tempo can be doubled or halved.

## Plan language and compile (generate)
- R-IDEA-20104 (missing): no grammar-constrained or draft-then-encode arm for the local model; only post-hoc validation and repair.
- R-IDEA-20106 (partly done): engine preconditions and patch overlaps are found only at compile; the fallback hides them instead of letting the LLM repair them.
- R-IDEA-20108 (partly done): no independent oracle checks compiled plan fields (bar durations, bar count, key, chords) at note level.
- R-IDEA-20114 (partly done): ideas stated in free-text rationale are not checked against the notes; only TENSION and CADENCE are.

## Measurement (evaluate)
- R-IDEA-20111 (partly done): no omitted-target baseline, so hitting a default such as 4/4 counts as following the brief; judge validation is pending.

## Editing (edit)
- R-IDEA-20112 (partly done): regeneration keeps the rest unchanged, but the new span's seams and form are not checked or shown before approval.
- R-IDEA-20113 (partly done): the regenerate action takes no per-measure controls (density, leap, range) and reports no control results.
