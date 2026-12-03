# Contract: compiled motifs and theme recurrence (MG-615)

## mgl::compile (unchanged signature)
`CompileResult compile(const Document&, const CompileOptions&)`
Postconditions added:
1. `composition->motifs` lists each played THEME/PHRASE once (rules in data-model.md).
2. Every note in a theme-tiled cell has `motifId == <theme name>`; engine notes have an empty `motifId`.
3. MIDI bytes from `midi::` export are identical to the pre-change compiler for the same plan and seed.

## analysis::computeMetrics -> `longform.theme_recurrence`
- unknown=true, explanation "no motif or sections" | "no notes tagged with a motif".
- unknown=false, value in [0,1], explanation "theme NAME present in K of N sections".
- compositeScore excludes it when unknown (existing behaviour).
