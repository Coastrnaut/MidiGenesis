# dr-s07 missing and partly done ideas

Slice dr-s07 (RP-176 re-read audit: manifest.json, reread-C01.json, reread-C02.json), read directly at pin f91f77541.

## Generate: plan and brief fidelity
- R-IDEA-40704 (partly done, b:MG-668): studio adherence reports tempo, key, section count and chord per field, but not metre, bar duration or length. The literature shows these are the fields models miss most.
- R-IDEA-40705 (missing, c): nothing shows the musician which brief phrase became which MGL field before notes are written. Translation and planner errors are only caught after the song has been realised.
- R-IDEA-40712 (partly done, c): development forms are detected in analysis, but a plan cannot name an operation on a motif and have it realised (FOLLOW and VARIATION are recorded but not realised). Recurrence is checkable; development is not.

## Edit and recover: repair and failure
- R-IDEA-40710 (partly done, b:new): the MGL repair turn reduces the first error, but it sends no witness or preservation set to the model and does not refuse a repair that breaks a check that was passing before.
- R-IDEA-40706 (missing, c): when the final check fails after repair, there is no explicit failed-delivery outcome with a trace. Unrealised constructs show only as warnings next to a delivered song.

## Hear: boundary diagnostics
- R-IDEA-40711 (partly done, b:new): MG-753 finds cadences at phrase ends, but nothing checks for a long note (at least 1.25 beats, then a shorter note) at the boundary, and no per-phrase report combines both markers.

## Research records
- R-IDEA-40703 (partly done, b:RP-176): the report wording is fixed, but assertionoutline.md:56 and counterarguments.md:4 still say "bar-duration bookkeeping".
- R-IDEA-40701 (missing, c): the manifest's "pdf" field also points to .xml, .md, .html and .docx sources, and no field records the format.
