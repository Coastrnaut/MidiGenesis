# Research: MG-5430

- `TonalPlan::chords[].roman` has one reader, `prog::renderHarmonicMap`, which uses starts, ends and pitch classes only. `tonalPlan` is called by the note maker and by `tests/unit/test_tonal_motion.cpp`. So the label reaches no file and no hash: nothing stored changes (AC-2, AC-3).
- No text in `tests`, `resources` or `docs` holds `in 0M` or the like.
- Decision: the spelling of MG-5358. Alternative: `C` and `Cm`; rejected, two spellings for one thing.
