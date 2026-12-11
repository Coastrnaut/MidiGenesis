# w4-s03 missing and partly-done ideas (C03.json)

Source: docs/lab/paper/evidence/literature/C03.json at f91f77541.

## Generation scope and tuning
- R-IDEA-20306 (partly done): state the covered idioms (52 Western profiles, 12-TET, functional tonality) and warn when a brief asks for an unrepresented tradition. Only a generic default-preset notice exists.
- R-IDEA-20307 (missing): a tuning table or microtonal engine; today only hand-drawn pitch bend leaves 12-TET.
- R-IDEA-20301 (partly done): non-default genre briefs collapsed onto one preset; the alias table exists but the re-measure (MG-819) is pending.

## Engine behaviour the musician can see
- R-IDEA-20302 (partly done): chord-aware lead engines are optional, not the default.
- R-IDEA-20310 (partly done): named failure with a relaxation hint and a time limit when constraints cannot all be met; only some engines name infeasibility.
- R-IDEA-20311 (missing): list per engine which rules are guaranteed and which are only optimised, with soft-rule violation counts per result.
- R-IDEA-20312 (missing): label each check as exact (surface) or analyser-based (key, chords, sections), so a pass is not read as how the music is heard.

## Studies
- R-IDEA-20304 (missing): offline memorisation screen of model-written motifs against public-domain tunes (lower bound only).
- R-IDEA-20314 (missing): checked LLM-only arm (LLM writes notes, same checks rerank) beside plan plus engine.
- R-IDEA-20309 (partly done): report cross-compiler hash agreement already implied by CI and local runs.
